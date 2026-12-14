#include "convert.h"

#include <algorithm>
#include <array>
#include <climits>
#include <cstring>
#include <limits>
#include <optional>
#include <vector>

#include <QCollator>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QImageReader>
#include <QImageWriter>
#include <QPainter>
#include <QTemporaryDir>
#include <QXmlStreamWriter>

#include "d1formats/d1cel.h"
#include "d1formats/d1celtileset.h"
#include "d1formats/d1cl2.h"
#include "d1formats/d1gif.h"
#include "d1formats/d1image.h"
#include "d1formats/d1pcx.h"
#include "d1formats/d1trn.h"
#include "mpq/mpqarchive.h"
#include "palette/d1pal.h"
#include "palette/monstertrnvariants.h"
#include "tiledtilesets.h"
#include "widgets/leveltabframewidget.h"

namespace Convert {

namespace {

// Report the progress to the log, and stop the conversion if it is canceled
void step(Log &log, int done, int total)
{
    if (!log.progress(done, total)) {
        throw Canceled();
    }
}

QCollator naturalCollator()
{
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    return collator;
}

// Draw a sprite frame at the bottom center of a cell of a Tiled tileset, which is where Tiled anchors tile objects on
// isometric maps, the game draws the sprites of monsters and objects centered on their tile the same way
void drawInCell(QPainter &painter, const QRect &cell, const QImage &frame, const QString &name, Log &log)
{
    if (frame.width() > cell.width() || frame.height() > cell.height()) {
        log.warn(QString("The %1x%2 frame of %3 is cropped to the %4x%5 tile.").arg(frame.width()).arg(frame.height()).arg(name).arg(cell.width()).arg(cell.height()));
    }
    painter.setClipRect(cell);
    painter.drawImage(cell.x() + (cell.width() - frame.width()) / 2, cell.bottom() + 1 - frame.height(), frame);
}

QByteArray subtileKey(const QList<quint16> &frameIndices)
{
    QByteArray key;
    key.reserve(frameIndices.count() * 2);
    for (quint16 index : frameIndices) {
        key.append(static_cast<char>(index & 0xFF));
        key.append(static_cast<char>(index >> 8));
    }
    return key;
}

} // namespace

void fail(const QString &message)
{
    throw Error(message);
}

GfxType gfxTypeFromSuffix(const QString &suffix)
{
    const QString s = suffix.toLower();
    if (s == "cel")
        return GfxType::Cel;
    if (s == "cl2")
        return GfxType::Cl2;
    if (s == "clx")
        return GfxType::Clx;
    return GfxType::None;
}

bool isReadableImage(const QString &path)
{
    return QImageReader::supportedImageFormats().contains(QFileInfo(path).suffix().toLower().toLatin1());
}

bool isWritableImageSuffix(const QString &suffix)
{
    const QString s = suffix.toLower();
    return s == "gif" || QImageWriter::supportedImageFormats().contains(s.toLatin1());
}

QString siblingPath(const QString &path, const QString &extension)
{
    QFileInfo fileInfo(path);
    return fileInfo.absolutePath() + "/" + fileInfo.completeBaseName() + "." + extension;
}

void ensureWritable(const QString &path)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append)) {
        fail("Failed to open " + path + " for writing: " + file.errorString());
    }
}

QList<QImage> readImages(const QString &path)
{
    QImageReader reader(path);
    QList<QImage> images;
    while (true) {
        QImage image = reader.read();
        if (image.isNull()) {
            break;
        }
        // indexed images stay indexed, so frames keep the palette indices if the colors match the palette (e.g. a PCX)
        images.append(image.format() == QImage::Format_Indexed8 ? image : image.convertToFormat(QImage::Format_ARGB32));
    }
    if (images.isEmpty()) {
        fail("Failed to read image " + path + ": " + reader.errorString());
    }
    return images;
}

void saveImage(const QImage &image, const QString &path, D1Pal *pal)
{
    bool success;
    const QString suffix = QFileInfo(path).suffix().toLower();
    if (suffix == "gif") {
        success = D1Gif::save(path, { image });
    } else if (suffix == "pcx") {
        success = D1Pcx::save(path, image, pal);
    } else {
        success = image.save(path);
    }
    if (!success) {
        fail("Failed to write " + path);
    }
}

QList<QImage> splitSheet(const QImage &sheet, int frames, int groups, int columns)
{
    if (columns == 0) {
        if (groups != 0) {
            if (frames % groups != 0) {
                fail(QString("%1 frames can not be split equally in %2 groups.").arg(frames).arg(groups));
            }
            columns = frames / groups; // one row per group
        } else {
            columns = frames; // one row
        }
    }
    const int rows = (frames + columns - 1) / columns;
    if (sheet.width() % columns != 0 || sheet.height() % rows != 0) {
        fail(QString("The %1x%2 sheet can not be split into %3 column(s) and %4 row(s) of equally sized frames.")
                 .arg(sheet.width())
                 .arg(sheet.height())
                 .arg(columns)
                 .arg(rows));
    }
    const int frameWidth = sheet.width() / columns;
    const int frameHeight = sheet.height() / rows;

    QList<QImage> images;
    for (int i = 0; i < frames; i++) {
        images.append(sheet.copy((i % columns) * frameWidth, (i / columns) * frameHeight, frameWidth, frameHeight));
    }
    return images;
}

QImage frameImage(D1Gfx &gfx, int frameIndex, bool indexed)
{
    if (gfx.getFrameWidth(frameIndex) == 0 || gfx.getFrameHeight(frameIndex) == 0) {
        return QImage();
    }
    return indexed ? gfx.getFrameIndexedImage(frameIndex) : gfx.getFrameImage(frameIndex);
}

int equalGroupSize(D1Gfx &gfx)
{
    int size = 0;
    for (int i = 0; i < gfx.getGroupCount(); i++) {
        QPair<quint16, quint16> group = gfx.getGroupFrameIndices(i);
        int groupSize = group.second - group.first + 1;
        if (i != 0 && groupSize != size) {
            return 0;
        }
        size = groupSize;
    }
    return size;
}

void loadSprite(D1Gfx &gfx, const QString &path, GfxType type)
{
    OpenAsParam params;
    params.celFilePath = path;
    bool success;
    if (type == GfxType::Cel) {
        success = D1Cel::load(gfx, path, params);
    } else {
        success = D1Cl2::load(gfx, path, type == GfxType::Clx, params);
    }
    if (!success) {
        fail("Failed to load " + path);
    }
}

QSet<QString> writeFrames(D1Gfx &gfx, const QString &folder, const QString &inputPath, const QString &extension, QList<int> *emptyFrames)
{
    QDir dir(folder);
    if (!dir.mkpath(".")) {
        fail("Failed to create folder " + folder);
    }

    // same naming as the export of the GUI
    const QString baseName = QFileInfo(inputPath).fileName().replace(".", "_");
    QSet<QString> written;
    for (int i = 0; i < gfx.getFrameCount(); i++) {
        QImage image = frameImage(gfx, i, extension == "pcx");
        if (image.isNull()) {
            emptyFrames->append(i);
            image = QImage(1, 1, QImage::Format_ARGB32);
            image.fill(Qt::transparent);
        }
        const QString fileName = QString("%1_frame%2.%3").arg(baseName).arg(i, 4, 10, QChar('0')).arg(extension);
        saveImage(image, dir.filePath(fileName), gfx.getPalette());
        written.insert(fileName);
    }
    return written;
}

QString sheetProblem(D1Gfx &gfx, bool *fitsFolder)
{
    *fitsFolder = true;
    if (equalGroupSize(gfx) == 0) {
        return "The groups of the sprite have different frame counts, which a sheet can not represent.";
    }
    int width = 0;
    int height = 0;
    for (int i = 0; i < gfx.getFrameCount(); i++) {
        const int frameWidth = gfx.getFrameWidth(i);
        const int frameHeight = gfx.getFrameHeight(i);
        if (frameWidth == 0 || frameHeight == 0) {
            continue; // empty frames become transparent cells
        }
        if (width != 0 && (frameWidth != width || frameHeight != height)) {
            return "The frames of the sprite differ in size, which a sheet can not represent.";
        }
        width = frameWidth;
        height = frameHeight;
    }
    if (width == 0) {
        *fitsFolder = false;
        return "The sprite has no visible frames.";
    }
    return QString();
}

QImage spriteSheet(D1Gfx &gfx, bool indexed)
{
    const int framesPerGroup = equalGroupSize(gfx);
    int width = 0;
    int height = 0;
    for (int i = 0; i < gfx.getFrameCount() && width == 0; i++) {
        if (gfx.getFrameWidth(i) != 0 && gfx.getFrameHeight(i) != 0) {
            width = gfx.getFrameWidth(i);
            height = gfx.getFrameHeight(i);
        }
    }

    // QPainter can not draw indexed images so they are copied directly
    QImage sheet(width * framesPerGroup, height * gfx.getGroupCount(), indexed ? QImage::Format_Indexed8 : QImage::Format_ARGB32);
    if (indexed) {
        sheet.fill(0);
    } else {
        sheet.fill(Qt::transparent);
    }
    QPainter painter;
    if (!indexed) {
        painter.begin(&sheet);
    }
    for (int i = 0; i < gfx.getFrameCount(); i++) {
        const QImage image = frameImage(gfx, i, indexed);
        if (image.isNull()) {
            continue;
        }
        const int x = (i % framesPerGroup) * width;
        const int y = (i / framesPerGroup) * height;
        if (!indexed) {
            painter.drawImage(x, y, image);
            continue;
        }
        sheet.setColorTable(image.colorTable());
        for (int row = 0; row < height; row++) {
            memcpy(sheet.scanLine(y + row) + x, image.constScanLine(row), width);
        }
    }
    if (!indexed) {
        painter.end();
    }
    return sheet;
}

void Tileset::load(const QString &celPath, D1Pal *pal, Log &log)
{
    gfx.setPalette(pal);
    OpenAsParam params;
    params.celFilePath = celPath;
    const QString solPath = siblingPath(celPath, "sol");
    const QString minPath = siblingPath(celPath, "min");
    const QString tilPath = siblingPath(celPath, "til");
    if (!sol.load(solPath)) {
        fail("Failed to load " + solPath);
    }
    std::map<unsigned, D1CEL_FRAME_TYPE> celFrameTypes;
    if (!min.load(minPath, &gfx, &sol, celFrameTypes, params)) {
        fail("Failed to load " + minPath);
    }
    if (!til.load(tilPath, &min)) {
        fail("Failed to load " + tilPath);
    }
    if (!D1CelTileset::load(gfx, celFrameTypes, celPath, params)) {
        fail("Failed to load " + celPath);
    }

    int missingFrames = 0;
    for (int i = 0; i < min.getSubtileCount(); i++) {
        for (quint16 frameRef : min.getCelFrameIndices(i)) {
            if (frameRef > gfx.getFrameCount()) {
                missingFrames++;
            }
        }
    }
    if (missingFrames != 0) {
        log.warn(QString("%1 refers to %2 frame(s) that %3 does not have, they are left empty.").arg(QDir::toNativeSeparators(minPath)).arg(missingFrames).arg(QDir::toNativeSeparators(celPath)));
    }
}

bool isTilesetCel(const QString &path)
{
    return gfxTypeFromSuffix(QFileInfo(path).suffix()) == GfxType::Cel
        && QFileInfo::exists(siblingPath(path, "min"))
        && QFileInfo::exists(siblingPath(path, "til"))
        && QFileInfo::exists(siblingPath(path, "sol"));
}

QImage tilesetSheet(D1Min &min, D1Til &til, bool isometric, int columns, const std::function<TileOverlays(int)> &tileOverlays)
{
    const int tileCount = til.getTileCount();
    const int subtileWidth = min.getSubtileWidth() * MICRO_WIDTH;
    const int subtileHeight = min.getSubtileHeight() * MICRO_HEIGHT;
    const int tileWidth = isometric ? subtileWidth * TILE_WIDTH : subtileWidth * TILE_SIZE;
    const int tileHeight = isometric ? subtileHeight + subtileWidth / 2 : subtileHeight;
    const int rows = (tileCount + columns - 1) / columns;
    QImage sheet(tileWidth * columns, tileHeight * rows, QImage::Format_ARGB32);
    sheet.fill(Qt::transparent);
    QPainter painter(&sheet);
    for (int i = 0; i < tileCount; i++) {
        const TileOverlays overlays = tileOverlays(i);
        painter.drawImage((i % columns) * tileWidth, (i / columns) * tileHeight, isometric ? til.getTileImage(i, overlays) : til.getFlatTileImage(i, overlays));
    }
    painter.end();
    return sheet;
}

bool SpecialFrames::load(const QString &celPath, const QString &mapPath, const QString &tilesetPath, const GameData &gameData, D1Pal *pal)
{
    if (!mapPath.isEmpty()) {
        QString error;
        if (!D1Specials::load(mapPath, this->specials, error)) {
            fail(error);
        }
    } else if (!gameData.specialsFor(tilesetPath, this->specials)) {
        return false;
    }
    this->gfx.setPalette(pal);
    OpenAsParam params;
    params.celFilePath = celPath;
    params.celWidth = D1Specials::FRAME_WIDTH;
    if (!D1Cel::load(this->gfx, celPath, params)) {
        fail("Failed to load " + celPath);
    }
    return true;
}

TileOverlays SpecialFrames::tileOverlays(D1Til &til, int tileIndex)
{
    TileOverlays overlays;
    const std::array<int, TILE_SIZE> frames = this->specials.tileFrames(til.getSubtileIndices(tileIndex), &this->droppedFrames);
    for (int i = 0; i < TILE_SIZE; i++) {
        if (frames[i] < 0) {
            continue;
        }
        if (frames[i] >= this->gfx.getFrameCount()) {
            this->missingFrames++;
            continue;
        }
        overlays[i] = this->gfx.getFrameImage(frames[i]);
    }
    return overlays;
}

int SpecialFrames::frameCount()
{
    return this->gfx.getFrameCount();
}

QString defaultSpecialsPath(const QString &tilesetPath)
{
    const QFileInfo fileInfo(tilesetPath);
    return fileInfo.absolutePath() + "/" + fileInfo.completeBaseName() + "s." + fileInfo.suffix();
}

SheetTileset readTilesetSheet(const QImage &sheetImage, const QString &sheetName, int tileCount, const QList<QList<quint16>> *refTiles, int refSubtileCount, int subtileWidthFrames, int subtileHeightFrames, D1Gfx &gfx, Log &log)
{
    if (refTiles != nullptr) {
        tileCount = refTiles->count();
    }
    if (tileCount <= 0) {
        fail("The tileset needs at least one tile.");
    }
    const QImage sheet = sheetImage.convertToFormat(QImage::Format_ARGB32);

    // layout of the sheet
    const int subtileWidth = subtileWidthFrames * MICRO_WIDTH;
    const int tileWidth = subtileWidth * TILE_WIDTH * TILE_HEIGHT;
    if (sheet.width() % tileWidth != 0) {
        fail(QString("The sheet must be a multiple of %1px wide (a flat tile is 4 subtiles side by side), %2 is %3px wide.").arg(tileWidth).arg(sheetName).arg(sheet.width()));
    }
    const int columns = sheet.width() / tileWidth;
    const int rows = (tileCount + columns - 1) / columns;
    int tileHeight;
    if (subtileHeightFrames != 0) {
        tileHeight = subtileHeightFrames * MICRO_HEIGHT;
        if (sheet.height() != rows * tileHeight) {
            fail(QString("%1 tile(s) of %2x%3px in %4 column(s) need a %5x%6px sheet, %7 is %8x%9px.")
                     .arg(tileCount)
                     .arg(tileWidth)
                     .arg(tileHeight)
                     .arg(columns)
                     .arg(columns * tileWidth)
                     .arg(rows * tileHeight)
                     .arg(sheetName)
                     .arg(sheet.width())
                     .arg(sheet.height()));
        }
    } else {
        if (sheet.height() % rows != 0 || (sheet.height() / rows) % MICRO_HEIGHT != 0) {
            fail(QString("The %1px high sheet can not be split into %2 row(s) of tiles that are a multiple of %3px high (%4 tile(s) in %5 column(s)).")
                     .arg(sheet.height())
                     .arg(rows)
                     .arg(MICRO_HEIGHT)
                     .arg(tileCount)
                     .arg(columns));
        }
        tileHeight = sheet.height() / rows;
    }

    SheetTileset result;
    result.subtileHeight = tileHeight / MICRO_HEIGHT;
    D1Pal *pal = gfx.getPalette();

    // frames, deduplicated by their content
    QHash<QByteArray, quint16> frameLookup;
    auto addMicro = [&](const QImage &micro) -> quint16 {
        bool hasColor = false;
        for (int y = 0; y < MICRO_HEIGHT && !hasColor; y++) {
            for (int x = 0; x < MICRO_WIDTH; x++) {
                if (qAlpha(micro.pixel(x, y)) >= COLOR_ALPHA_LIMIT) {
                    hasColor = true;
                    break;
                }
            }
        }
        if (!hasColor) {
            return 0;
        }
        result.microCount++;

        D1GfxFrame frame;
        D1ImageFrame::load(frame, micro, pal);
        QByteArray key;
        key.reserve(MICRO_WIDTH * MICRO_HEIGHT * 2);
        for (int y = 0; y < MICRO_HEIGHT; y++) {
            for (int x = 0; x < MICRO_WIDTH; x++) {
                const D1GfxPixel pixel = frame.getPixel(x, y);
                key.append(pixel.isTransparent() ? '\1' : '\0');
                key.append(static_cast<char>(pixel.getPaletteIndex()));
            }
        }
        auto it = frameLookup.constFind(key);
        if (it != frameLookup.constEnd()) {
            return *it;
        }
        D1GfxFrame *newFrame = gfx.insertFrame(gfx.getFrameCount(), micro);
        LevelTabFrameWidget::selectFrameType(newFrame);
        const quint16 frameRef = gfx.getFrameCount(); // frame references of the subtiles start at 1
        frameLookup.insert(key, frameRef);
        return frameRef;
    };

    // subtiles
    std::vector<std::optional<QList<quint16>>> subtiles;
    QHash<QByteArray, int> subtileLookup;
    if (refTiles != nullptr) {
        // keep every subtile of the original tileset, including the unused ones
        int subtileCount = refSubtileCount;
        for (const QList<quint16> &tile : *refTiles) {
            for (quint16 index : tile) {
                subtileCount = std::max(subtileCount, index + 1);
            }
        }
        subtiles.resize(subtileCount);
    }

    for (int t = 0; t < tileCount; t++) {
        step(log, t, tileCount);
        const int tileX = (t % columns) * tileWidth;
        const int tileY = (t / columns) * tileHeight;
        QList<quint16> tile;
        for (int s = 0; s < TILE_WIDTH * TILE_HEIGHT; s++) {
            QList<quint16> frameIndices;
            for (int y = 0; y < tileHeight; y += MICRO_HEIGHT) {
                for (int x = 0; x < subtileWidth; x += MICRO_WIDTH) {
                    frameIndices.append(addMicro(sheet.copy(tileX + s * subtileWidth + x, tileY + y, MICRO_WIDTH, MICRO_HEIGHT)));
                }
            }
            const QByteArray key = subtileKey(frameIndices);

            int index;
            if (refTiles != nullptr) {
                index = (*refTiles)[t][s];
                std::optional<QList<quint16>> &subtile = subtiles[index];
                if (!subtile) {
                    subtile = frameIndices;
                    if (!subtileLookup.contains(key)) {
                        subtileLookup.insert(key, index);
                    }
                } else if (*subtile != frameIndices) {
                    // the subtile looks different here than where it was used before
                    const int originalIndex = index;
                    auto it = subtileLookup.constFind(key);
                    if (it != subtileLookup.constEnd()) {
                        index = *it;
                    } else {
                        index = static_cast<int>(subtiles.size());
                        subtiles.push_back(frameIndices);
                        subtileLookup.insert(key, index);
                        result.splitSubtiles.insert(index, originalIndex);
                    }
                    log.warn(QString("Subtile %1 of tile %2 differs from the other uses of subtile %3, using subtile %4 instead.")
                                 .arg(s + 1)
                                 .arg(t + 1)
                                 .arg(originalIndex + 1)
                                 .arg(index + 1));
                }
            } else {
                auto it = subtileLookup.constFind(key);
                if (it != subtileLookup.constEnd()) {
                    index = *it;
                } else {
                    index = static_cast<int>(subtiles.size());
                    subtiles.push_back(frameIndices);
                    subtileLookup.insert(key, index);
                }
            }
            tile.append(index);
        }
        result.tiles.append(tile);
    }

    if (gfx.getFrameCount() > MAX_TILESET_FRAMES) {
        fail(QString("The tileset needs %1 frames, but a tileset can hold at most %2.").arg(gfx.getFrameCount()).arg(MAX_TILESET_FRAMES));
    }

    for (const std::optional<QList<quint16>> &subtile : subtiles) {
        if (!subtile) {
            result.unusedSubtiles++;
        }
        result.subtiles.append(subtile ? *subtile : QList<quint16>());
    }
    return result;
}

void checkTileHeight(const SheetTileset &tileset, int currentHeight)
{
    if (tileset.subtileHeight != currentHeight && tileset.subtileHeight > D1Min::MAX_SUBTILE_HEIGHT) {
        fail(QString("The tiles of the sheet would be %1 frames high, but they can be at most %2 frames high. Check that the sheet holds %3 megatiles.").arg(tileset.subtileHeight).arg(D1Min::MAX_SUBTILE_HEIGHT).arg(tileset.tiles.count()));
    }
}

void applyTileset(const SheetTileset &tileset, D1Min &min, D1Til &til, D1Sol &sol, const QString &solName, Log &log)
{
    checkTileHeight(tileset, min.getSubtileHeight());
    const bool changeHeight = min.getSubtileHeight() != tileset.subtileHeight;
    while (min.getSubtileCount() != 0) {
        min.removeSubtile(min.getSubtileCount() - 1);
    }
    if (changeHeight) {
        // without subtiles the height can be changed without affecting them
        min.setSubtileHeight(tileset.subtileHeight);
    }
    QList<quint16> emptySubtile;
    for (int i = 0; i < min.getSubtileWidth() * tileset.subtileHeight; i++) {
        emptySubtile.append(0);
    }
    for (int i = 0; i < tileset.subtiles.count(); i++) {
        min.insertSubtile(i, tileset.subtiles[i].isEmpty() ? emptySubtile : tileset.subtiles[i]);
    }
    if (tileset.unusedSubtiles != 0) {
        log.warn(QString("%1 subtile(s) of the original tileset are not used by any tile, they are left empty.").arg(tileset.unusedSubtiles));
    }

    while (til.getTileCount() != 0) {
        til.removeTile(til.getTileCount() - 1);
    }
    for (int t = 0; t < tileset.tiles.count(); t++) {
        til.insertTile(t, tileset.tiles[t]);
    }

    const int subtileCount = tileset.subtiles.count();
    if (sol.getSubtileCount() > subtileCount) {
        log.warn(QString("%1 has more entries than the tileset has subtiles, the extra ones are dropped.").arg(solName));
    }
    while (sol.getSubtileCount() > subtileCount) {
        sol.removeSubtile(sol.getSubtileCount() - 1);
    }
    while (sol.getSubtileCount() < subtileCount) {
        sol.createSubtile();
    }
    for (auto it = tileset.splitSubtiles.cbegin(); it != tileset.splitSubtiles.cend(); ++it) {
        sol.setSubtileProperties(it.key(), sol.getSubtileProperties(it.value()));
    }
}

namespace {

// A color of a sheet and how many pixels have it
struct SheetColor {
    QRgb rgb;
    double weight;
    double luma;
    // chromaticity, the share of red and green, which is the same for every shade of a color
    double red;
    double green;
};

double colorLuma(QRgb rgb)
{
    return 0.299 * qRed(rgb) + 0.587 * qGreen(rgb) + 0.114 * qBlue(rgb);
}

double chromaDistance(const SheetColor &color, double red, double green)
{
    const double dr = color.red - red;
    const double dg = color.green - green;
    return dr * dr + dg * dg;
}

// Group the colors by hue (k-means on their chromaticity), so each group can become a ramp of shades
QList<QList<SheetColor>> clusterByHue(const QList<SheetColor> &colors, int count)
{
    // start from the most used color, then repeatedly the one furthest from the picked ones, weighted by its use
    QList<std::pair<double, double>> centers;
    const SheetColor *heaviest = &colors[0];
    for (const SheetColor &color : colors) {
        if (color.weight > heaviest->weight) {
            heaviest = &color;
        }
    }
    centers.append({ heaviest->red, heaviest->green });
    while (centers.count() < count) {
        const SheetColor *furthest = nullptr;
        double furthestScore = 0;
        for (const SheetColor &color : colors) {
            double nearest = std::numeric_limits<double>::max();
            for (const auto &center : centers) {
                nearest = std::min(nearest, chromaDistance(color, center.first, center.second));
            }
            const double score = nearest * color.weight;
            if (score > furthestScore) {
                furthestScore = score;
                furthest = &color;
            }
        }
        if (furthest == nullptr) {
            break; // fewer hues than ramps
        }
        centers.append({ furthest->red, furthest->green });
    }

    std::vector<int> assignment(colors.count(), -1);
    for (int iteration = 0; iteration < 50; iteration++) {
        bool changed = false;
        for (int i = 0; i < colors.count(); i++) {
            int best = 0;
            double bestDistance = std::numeric_limits<double>::max();
            for (int c = 0; c < centers.count(); c++) {
                const double distance = chromaDistance(colors[i], centers[c].first, centers[c].second);
                if (distance < bestDistance) {
                    bestDistance = distance;
                    best = c;
                }
            }
            if (assignment[i] != best) {
                assignment[i] = best;
                changed = true;
            }
        }
        if (!changed) {
            break;
        }
        for (int c = 0; c < centers.count(); c++) {
            double red = 0, green = 0, weight = 0;
            for (int i = 0; i < colors.count(); i++) {
                if (assignment[i] == c) {
                    red += colors[i].red * colors[i].weight;
                    green += colors[i].green * colors[i].weight;
                    weight += colors[i].weight;
                }
            }
            if (weight != 0) {
                centers[c] = { red / weight, green / weight };
            }
        }
    }

    QList<QList<SheetColor>> clusters;
    for (int c = 0; c < centers.count(); c++) {
        QList<SheetColor> cluster;
        for (int i = 0; i < colors.count(); i++) {
            if (assignment[i] == c) {
                cluster.append(colors[i]);
            }
        }
        if (!cluster.isEmpty()) {
            clusters.append(cluster);
        }
    }
    return clusters;
}

double clusterWeight(const QList<SheetColor> &cluster)
{
    double weight = 0;
    for (const SheetColor &color : cluster) {
        weight += color.weight;
    }
    return weight;
}

// With fewer hues than ramps, give the most used hues more ramps by splitting them into their brighter and darker half
void splitByBrightness(QList<QList<SheetColor>> &clusters, int count)
{
    while (clusters.count() < count) {
        int best = -1;
        for (int c = 0; c < clusters.count(); c++) {
            if (clusters[c].count() >= 2 && (best == -1 || clusterWeight(clusters[c]) > clusterWeight(clusters[best]))) {
                best = c;
            }
        }
        if (best == -1) {
            return;
        }
        QList<SheetColor> cluster = clusters.takeAt(best);
        std::sort(cluster.begin(), cluster.end(), [](const SheetColor &a, const SheetColor &b) { return a.luma > b.luma; });
        const double half = clusterWeight(cluster) / 2;
        double weight = 0;
        int split = 1;
        while (split < cluster.count() - 1 && weight + cluster[split - 1].weight < half) {
            weight += cluster[split - 1].weight;
            split++;
        }
        clusters.append(cluster.mid(0, split));
        clusters.append(cluster.mid(split));
    }
}

// A ramp of shades from the brightest color of the cluster down to almost black, in even steps of brightness so that
// each light level of the game darkens it by the same amount: the step after the last shade would be black, as in the
// palettes of the game. The shades start at firstShade (the first ramp starts at 1, color 0 is black). The hue of each
// shade comes from the colors of the cluster with about that brightness.
std::array<QRgb, LEVEL_PALETTE_RAMP> makeRamp(const QList<SheetColor> &cluster, int firstShade)
{
    const int steps = LEVEL_PALETTE_RAMP - firstShade;
    double maxLuma = 0;
    for (const SheetColor &color : cluster) {
        maxLuma = std::max(maxLuma, color.luma);
    }

    // the mean color of the colors that fall on each shade
    struct Band {
        double red = 0, green = 0, blue = 0, luma = 0, weight = 0;
    };
    std::array<Band, LEVEL_PALETTE_RAMP> bands;
    for (const SheetColor &color : cluster) {
        const int shade = maxLuma == 0 ? LEVEL_PALETTE_RAMP - 1 : std::clamp(firstShade + qRound(steps * (1 - color.luma / maxLuma)), firstShade, LEVEL_PALETTE_RAMP - 1);
        Band &band = bands[shade];
        band.red += qRed(color.rgb) * color.weight;
        band.green += qGreen(color.rgb) * color.weight;
        band.blue += qBlue(color.rgb) * color.weight;
        band.luma += color.luma * color.weight;
        band.weight += color.weight;
    }

    std::array<QRgb, LEVEL_PALETTE_RAMP> ramp = {};
    for (int shade = firstShade; shade < LEVEL_PALETTE_RAMP; shade++) {
        // a shade without colors takes the hue of the nearest one with colors, preferring the brighter one
        const Band *band = nullptr;
        for (int distance = 0; band == nullptr; distance++) {
            for (const int other : { shade - distance, shade + distance }) {
                if (band == nullptr && other >= 0 && other < LEVEL_PALETTE_RAMP && bands[other].weight != 0) {
                    band = &bands[other];
                }
            }
        }
        const double luma = band->luma / band->weight;
        const double target = maxLuma * (LEVEL_PALETTE_RAMP - shade) / steps;
        const double scale = luma == 0 ? 0 : target / luma / band->weight;
        const auto channel = [scale](double value) { return std::clamp(qRound(value * scale), 0, 255); };
        ramp[shade] = qRgb(channel(band->red), channel(band->green), channel(band->blue));
    }
    return ramp;
}

} // namespace

QImage makeLevelPalette(const QImage &sheet, D1Pal &pal)
{
    D1Pal defaultPal;
    defaultPal.load(D1Pal::DEFAULT_PATH);
    for (int i = 0; i < D1PAL_COLORS; i++) {
        pal.setColor(i, i < LEVEL_PALETTE_COLORS ? QColor(0, 0, 0) : defaultPal.getColor(i));
    }

    const QImage source = sheet.convertToFormat(QImage::Format_ARGB32);
    QHash<QRgb, int> usage;
    for (int y = 0; y < source.height(); y++) {
        const QRgb *line = reinterpret_cast<const QRgb *>(source.constScanLine(y));
        for (int x = 0; x < source.width(); x++) {
            if (qAlpha(line[x]) >= COLOR_ALPHA_LIMIT) {
                usage[line[x] | 0xFF000000]++;
            }
        }
    }

    // the level colors: one ramp per hue, the most used hues first, color 0 is always black (the first shade of the
    // first ramp), so that ramp goes to the least used hue
    const int rampCount = LEVEL_PALETTE_COLORS / LEVEL_PALETTE_RAMP;
    if (!usage.isEmpty()) {
        QList<SheetColor> colors;
        for (auto it = usage.cbegin(); it != usage.cend(); ++it) {
            const QRgb rgb = it.key();
            const double sum = qRed(rgb) + qGreen(rgb) + qBlue(rgb);
            colors.append({ rgb, static_cast<double>(it.value()), colorLuma(rgb), sum == 0 ? 1.0 / 3 : qRed(rgb) / sum, sum == 0 ? 1.0 / 3 : qGreen(rgb) / sum });
        }
        // the same colors give the same palette
        std::sort(colors.begin(), colors.end(), [](const SheetColor &a, const SheetColor &b) { return a.rgb < b.rgb; });

        QList<QList<SheetColor>> clusters = clusterByHue(colors, rampCount);
        splitByBrightness(clusters, rampCount);
        std::stable_sort(clusters.begin(), clusters.end(), [](const QList<SheetColor> &a, const QList<SheetColor> &b) { return clusterWeight(a) > clusterWeight(b); });
        for (int c = 0; c < clusters.count(); c++) {
            const int rampIndex = (c + 1) % rampCount;
            const int firstShade = rampIndex == 0 ? 1 : 0;
            const std::array<QRgb, LEVEL_PALETTE_RAMP> ramp = makeRamp(clusters[c], firstShade);
            for (int shade = firstShade; shade < LEVEL_PALETTE_RAMP; shade++) {
                pal.setColor(rampIndex * LEVEL_PALETTE_RAMP + shade, QColor(ramp[shade]));
            }
        }
    }

    // map the sheet to the level colors
    QVector<QRgb> colorTable;
    for (int i = 0; i < D1PAL_COLORS; i++) {
        colorTable.append(pal.getColor(i).rgb());
    }
    const quint8 transparentIndex = D1PAL_COLORS - 1;
    colorTable[transparentIndex] = qRgba(0, 0, 0, 0);
    QImage result(source.width(), source.height(), QImage::Format_Indexed8);
    result.setColorTable(colorTable);
    QHash<QRgb, quint8> mapped;
    for (int y = 0; y < source.height(); y++) {
        const QRgb *src = reinterpret_cast<const QRgb *>(source.constScanLine(y));
        uchar *dst = result.scanLine(y);
        for (int x = 0; x < source.width(); x++) {
            if (qAlpha(src[x]) < COLOR_ALPHA_LIMIT) {
                dst[x] = transparentIndex;
                continue;
            }
            const QRgb rgb = src[x] | 0xFF000000;
            auto it = mapped.constFind(rgb);
            if (it == mapped.constEnd()) {
                int best = 0;
                int bestDistance = INT_MAX;
                for (int i = 0; i < LEVEL_PALETTE_COLORS; i++) {
                    const int dr = qRed(rgb) - qRed(colorTable[i]);
                    const int dg = qGreen(rgb) - qGreen(colorTable[i]);
                    const int db = qBlue(rgb) - qBlue(colorTable[i]);
                    const int distance = dr * dr + dg * dg + db * db;
                    if (distance < bestDistance) {
                        bestDistance = distance;
                        best = i;
                    }
                }
                it = mapped.insert(rgb, static_cast<quint8>(best));
            }
            dst[x] = *it;
        }
    }
    return result;
}

void writeTiledTileset(const QString &path, const QString &name, const QString &imagePath, const QSize &imageSize, int tileSize, int columns, const QStringList &tileNames)
{
    ensureWritable(path);
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        fail("Failed to open " + path + " for writing: " + file.errorString());
    }

    QXmlStreamWriter xml(&file);
    xml.setAutoFormatting(true);
    xml.setAutoFormattingIndent(1);
    xml.writeStartDocument();
    xml.writeStartElement("tileset");
    xml.writeAttribute("version", "1.2");
    xml.writeAttribute("name", name);
    xml.writeAttribute("tilewidth", QString::number(tileSize));
    xml.writeAttribute("tileheight", QString::number(tileSize));
    xml.writeAttribute("tilecount", QString::number(tileNames.count()));
    xml.writeAttribute("columns", QString::number(columns));
    xml.writeStartElement("image");
    xml.writeAttribute("source", QDir(QFileInfo(path).absolutePath()).relativeFilePath(QFileInfo(imagePath).absoluteFilePath()));
    xml.writeAttribute("width", QString::number(imageSize.width()));
    xml.writeAttribute("height", QString::number(imageSize.height()));
    xml.writeEndElement();
    for (int i = 0; i < tileNames.count(); i++) {
        if (tileNames[i].isEmpty()) {
            continue;
        }
        xml.writeStartElement("tile");
        xml.writeAttribute("id", QString::number(i));
        xml.writeStartElement("properties");
        xml.writeStartElement("property");
        xml.writeAttribute("name", "name");
        xml.writeAttribute("value", tileNames[i]);
        xml.writeEndElement();
        xml.writeEndElement();
        xml.writeEndElement();
    }
    xml.writeEndElement();
    xml.writeEndDocument();

    if (xml.hasError() || !file.flush()) {
        fail("Failed to write " + path);
    }
}

QString findGameFolder(const QString &input, const QString &probe)
{
    QString folder = QDir::cleanPath(QFileInfo(input).absoluteFilePath());
    if (resolvePath(folder, probe).isEmpty()) {
        folder = QFileInfo(folder).absolutePath();
    }
    if (resolvePath(folder, probe).isEmpty()) {
        return QString();
    }
    return folder;
}

QString monstersProbe(const GameData &gameData)
{
    if (gameData.tiledMonsters.isEmpty()) {
        return QString();
    }
    return gameData.findMonster(gameData.tiledMonsters[0].monster)->sprite + "n.cl2";
}

QString objectsProbe(const GameData &gameData)
{
    // the first tile with graphics tells whether the input holds the objects
    const QList<GameData::TiledObject> &objects = gameData.tiledObjects;
    auto firstSprite = std::find_if(objects.begin(), objects.end(), [](const GameData::TiledObject &object) { return !object.sprite.isEmpty(); });
    return firstSprite != objects.end() ? firstSprite->sprite : QString();
}

TiledTilesetResult writeMonsterTileset(const QString &folder, const QString &folderName, const QString &outputPath, const GameData &gameData, D1Pal *pal, int columns, Log &log)
{
    const QList<GameData::TiledMonster> &monsters = gameData.tiledMonsters;

    using TiledTilesets::MONSTER_CELL_SIZE;
    if (columns == 0) {
        columns = TiledTilesets::MONSTER_COLUMNS;
    }
    const int rows = (monsters.count() + columns - 1) / columns;
    QImage sheet(MONSTER_CELL_SIZE * columns, MONSTER_CELL_SIZE * rows, QImage::Format_ARGB32);
    sheet.fill(Qt::transparent);
    QPainter painter(&sheet);

    QStringList names;
    int missing = 0;
    for (int i = 0; i < monsters.count(); i++) {
        step(log, i, monsters.count());
        const QString &name = monsters[i].name;
        const GameData::Monster &monster = *gameData.findMonster(monsters[i].monster);
        names.append(name);

        // the first frame of the monster standing, facing the viewer (the golem has no standing animation)
        QString spritePath;
        for (const char *letter : { "n", "w", "a" }) {
            spritePath = resolvePath(folder, monster.sprite + letter + ".cl2");
            if (!spritePath.isEmpty()) {
                break;
            }
        }
        if (spritePath.isEmpty()) {
            log.warn(QString("%1 not found in %2, the tile of %3 is left empty.").arg(monster.sprite + "n.cl2", folderName, name));
            missing++;
            continue;
        }
        D1Gfx gfx;
        loadSprite(gfx, spritePath, GfxType::Cl2);

        std::unique_ptr<D1Trn> trn;
        if (!monster.trn.isEmpty()) {
            const QString trnPath = resolvePath(folder, monster.trn);
            if (trnPath.isEmpty()) {
                log.warn(QString("%1 not found in %2, %3 is drawn without it.").arg(monster.trn, folderName, name));
            } else {
                trn = std::make_unique<D1Trn>(pal, true);
                if (!trn->load(trnPath)) {
                    fail("Failed to load " + trnPath);
                }
            }
        }
        gfx.setPalette(trn != nullptr ? trn->getResultingPalette() : pal);

        const QImage frame = gfx.getGroupCount() != 0 ? frameImage(gfx, gfx.getGroupFrameIndices(0).first) : QImage();
        if (frame.isNull()) {
            log.warn(QString("The first frame of %1 is empty, the tile of %2 is left empty.").arg(spritePath, name));
            missing++;
            continue;
        }
        drawInCell(painter, QRect((i % columns) * MONSTER_CELL_SIZE, (i / columns) * MONSTER_CELL_SIZE, MONSTER_CELL_SIZE, MONSTER_CELL_SIZE), frame, name, log);
    }
    painter.end();

    saveImage(sheet, outputPath, pal);
    TiledTilesetResult result;
    result.tsxPath = siblingPath(outputPath, "tsx");
    writeTiledTileset(result.tsxPath, TiledTilesets::MONSTERS_NAME, outputPath, sheet.size(), MONSTER_CELL_SIZE, columns, names);
    result.drawn = monsters.count() - missing;
    return result;
}

TiledTilesetResult writeObjectTileset(const QString &folder, const QString &folderName, const QString &outputPath, const GameData &gameData, D1Pal *pal, int columns, Log &log)
{
    const QList<GameData::TiledObject> &objects = gameData.tiledObjects;

    using TiledTilesets::OBJECT_CELL_SIZE;
    if (columns == 0) {
        columns = TiledTilesets::OBJECT_COLUMNS;
    }
    const int rows = (objects.count() + columns - 1) / columns;
    QImage sheet(OBJECT_CELL_SIZE * columns, OBJECT_CELL_SIZE * rows, QImage::Format_ARGB32);
    sheet.fill(Qt::transparent);
    QPainter painter(&sheet);

    QStringList names;
    TiledTilesetResult result;
    for (int i = 0; i < objects.count(); i++) {
        step(log, i, objects.count());
        const GameData::TiledObject &object = objects[i];
        names.append(object.name);
        const QRect cell = QRect((i % columns) * OBJECT_CELL_SIZE, (i / columns) * OBJECT_CELL_SIZE, OBJECT_CELL_SIZE, OBJECT_CELL_SIZE);
        if (object.sprite.isEmpty()) {
            if (!object.name.isEmpty()) {
                // a marker for the objects without graphics (the light), so they can be seen and picked in Tiled
                painter.setClipRect(cell);
                painter.setPen(Qt::black);
                painter.setBrush(QColor(255, 220, 64));
                painter.drawEllipse(QPoint(cell.center().x(), cell.bottom() - 16), 8, 8);
            }
            continue;
        }

        const QString spritePath = resolvePath(folder, object.sprite);
        if (spritePath.isEmpty()) {
            log.warn(QString("%1 not found in %2, the tile of %3 is left empty.").arg(object.sprite, folderName, object.name));
            continue;
        }
        D1Gfx gfx;
        loadSprite(gfx, spritePath, GfxType::Cel);
        gfx.setPalette(pal);

        const QImage frame = object.frame <= gfx.getFrameCount() ? frameImage(gfx, object.frame - 1) : QImage();
        if (frame.isNull()) {
            log.warn(QString("Frame %1 of %2 is missing or empty, the tile of %3 is left empty.").arg(object.frame).arg(spritePath, object.name));
            continue;
        }
        drawInCell(painter, cell, frame, object.name, log);
        result.drawn++;
    }
    painter.end();

    saveImage(sheet, outputPath, pal);
    result.tsxPath = siblingPath(outputPath, "tsx");
    writeTiledTileset(result.tsxPath, TiledTilesets::OBJECTS_NAME, outputPath, sheet.size(), OBJECT_CELL_SIZE, columns, names);
    return result;
}

int writeLevelTileset(const QString &celPath, const QString &specialsPath, int columns, const QString &outputPath, D1Pal *pal, const GameData &gameData, Log &log)
{
    Tileset tileset;
    tileset.load(celPath, pal, log);
    const int tileCount = tileset.til.getTileCount();
    if (tileCount == 0) {
        fail(QString("%1 has no tiles.").arg(QDir::toNativeSeparators(celPath)));
    }

    // the frames the game draws over the subtiles
    SpecialFrames specialFrames;
    bool hasSpecials = false;
    if (!specialsPath.isEmpty()) {
        hasSpecials = specialFrames.load(specialsPath, QString(), celPath, gameData, pal);
        if (!hasSpecials) {
            log.warn(QString("The game data (%1) has no special frames for %2, its tiles are drawn without them.").arg(gameData.name, QFileInfo(celPath).fileName()));
        }
    }
    const QImage sheet = tilesetSheet(tileset.min, tileset.til, true, columns, [&](int tileIndex) {
        return hasSpecials ? specialFrames.tileOverlays(tileset.til, tileIndex) : TileOverlays();
    });
    if (specialFrames.missingFrames != 0) {
        log.warn(QString("%1 has only %2 frame(s), %3 special frame(s) are left out.").arg(QDir::toNativeSeparators(specialsPath)).arg(specialFrames.frameCount()).arg(specialFrames.missingFrames));
    }

    ensureWritable(outputPath);
    saveImage(sheet, outputPath, pal);
    return tileCount;
}

namespace {

// The folder of the Tiled setup that output (see writeTiledKit) belongs to
QString tiledKitFolder(const QString &output)
{
    const QString parent = QFileInfo(QDir::cleanPath(QFileInfo(output).absoluteFilePath())).absolutePath();
    if (!QFileInfo::exists(output + "/diablo.tiled-project") && QFileInfo::exists(parent + "/diablo.tiled-project")) {
        return parent;
    }
    return output;
}

// Copy the DUN files under the folder subfolder of root (an extracted MPQ) to the same path under kitFolder. Files
// that are already there are kept, as they may have been edited. Returns the number of DUN files found.
int copyDunFiles(const QString &root, const QString &subfolder, const QString &rootName, const QString &kitFolder, Log &log)
{
    const QString source = resolvePath(root, subfolder);
    if (source.isEmpty()) {
        return 0;
    }
    QStringList files;
    QDirIterator it(source, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        if (QFileInfo(path).suffix().compare("dun", Qt::CaseInsensitive) == 0) {
            files.append(path);
        }
    }
    files.sort(Qt::CaseInsensitive);
    if (files.isEmpty()) {
        return 0;
    }

    const QDir sourceDir(source);
    int copied = 0;
    int kept = 0;
    for (const QString &path : files) {
        // the game looks the files up case-insensitively, so use the lower case names of the listfile
        const QString target = kitFolder + "/" + subfolder + "/" + sourceDir.relativeFilePath(path).toLower();
        if (QFileInfo::exists(target)) {
            kept++;
            continue;
        }
        if (!QDir().mkpath(QFileInfo(target).absolutePath()) || !QFile::copy(path, target)) {
            fail("Failed to write " + QDir::toNativeSeparators(target));
        }
        // the copy is to be edited, also when the source is read-only (e.g. a CD)
        QFile::setPermissions(target, QFile::permissions(target) | QFileDevice::WriteOwner);
        copied++;
    }
    const QString folder = QDir::toNativeSeparators(kitFolder + "/" + subfolder);
    log.info(QString("Copied %1 DUN file(s) of %2 to %3.").arg(copied).arg(rootName, folder));
    if (kept != 0) {
        log.info(QString("Kept %1 DUN file(s) that were already in %2.").arg(kept).arg(folder));
    }
    return files.count();
}

} // namespace

bool isTiledKitFile(const QString &path, bool hellfire, const TiledKitParts &parts)
{
    const bool dunFile = parts.dunFiles && QFileInfo(path).suffix().compare("dun", Qt::CaseInsensitive) == 0;
    if (hellfire) {
        return (parts.levels || dunFile) && path.startsWith("nlevels/", Qt::CaseInsensitive);
    }
    return ((parts.levels || dunFile) && path.startsWith("levels/", Qt::CaseInsensitive))
        || (parts.monsters && path.startsWith("monsters/", Qt::CaseInsensitive))
        || (parts.objects && path.startsWith("objects/", Qt::CaseInsensitive));
}

void writeTiledKit(const QString &folder, const QString &folderName, const QString &hellfireFolder, const QString &hellfireName, const QString &output, const TiledKitParts &parts, const GameData &gameData, Log &log)
{
    QString tilesetsFolder = output;
    if (QFileInfo::exists(output + "/diablo.tiled-project")) {
        tilesetsFolder = output + "/tilesets";
    }
    if (!QDir().mkpath(tilesetsFolder)) {
        fail("Failed to create folder " + QDir::toNativeSeparators(tilesetsFolder));
    }
    auto outputPath = [&tilesetsFolder](const QString &fileName) {
        return tilesetsFolder + "/" + fileName;
    };
    const QString usage = "Select DIABDAT.MPQ or the folder it is extracted to.";

    if (parts.levels) {
        // the folders of the extracted MPQs that the paths of the levels are relative to
        const QString diabloRoot = findGameFolder(folder, "levels");
        const QString hellfireRoot = hellfireFolder.isEmpty() ? QString() : findGameFolder(hellfireFolder, "nlevels");
        if (diabloRoot.isEmpty()) {
            fail(QString("No levels found in %1. %2").arg(folderName, usage));
        }
        if (!hellfireFolder.isEmpty() && hellfireRoot.isEmpty()) {
            fail(QString("No levels found in %1. Select HELLFIRE.MPQ or the folder it is extracted to.").arg(hellfireName));
        }

        std::map<QString, std::unique_ptr<D1Pal>> palettes;
        constexpr int LEVEL_COUNT = sizeof(TiledTilesets::LEVELS) / sizeof(TiledTilesets::LEVELS[0]);
        for (int i = 0; i < LEVEL_COUNT; i++) {
            step(log, i, LEVEL_COUNT);
            const TiledTilesets::LevelTileset &level = TiledTilesets::LEVELS[i];
            const QString imagePath = outputPath(level.image);
            const bool fromHellfire = level.hellfireCel != nullptr && !hellfireRoot.isEmpty();
            if (!fromHellfire && level.diabloCel == nullptr) {
                log.info(QString("Skipped %1, it needs HELLFIRE.MPQ.").arg(QDir::toNativeSeparators(imagePath)));
                continue;
            }
            const QString celName = fromHellfire ? level.hellfireCel : level.diabloCel;
            const QString celPath = resolvePath(fromHellfire ? hellfireRoot : diabloRoot, celName);
            if (celPath.isEmpty() || !isTilesetCel(celPath)) {
                fail(QString("%1 (with the .min, .til and .sol next to it) not found in %2.").arg(celName, fromHellfire ? hellfireName : folderName));
            }
            QString specialsPath;
            if (level.specials != nullptr) {
                if (!hellfireRoot.isEmpty()) {
                    specialsPath = resolvePath(hellfireRoot, level.specials);
                }
                if (specialsPath.isEmpty()) {
                    specialsPath = resolvePath(diabloRoot, level.specials);
                }
                if (specialsPath.isEmpty()) {
                    log.warn(QString("%1 not found, the tiles of %2 are drawn without its frames.").arg(level.specials, level.image));
                }
            }
            // the game reads the files of HELLFIRE.MPQ over the ones of DIABDAT.MPQ, the town of Hellfire uses the
            // palette of DIABDAT.MPQ
            D1Pal *pal = paletteFor(celPath, gameData, palettes);
            if (fromHellfire && pal->getFilePath().startsWith(':')) {
                pal = paletteFor(diabloRoot + "/" + celName, gameData, palettes);
            }
            const int tiles = writeLevelTileset(celPath, specialsPath, level.columns, imagePath, pal, gameData, log);
            const QString palName = pal->getFilePath().startsWith(':') ? QString("the built-in palette") : QFileInfo(pal->getFilePath()).fileName();
            log.info(QString("Wrote %1: %2 tile(s) with %3.").arg(QDir::toNativeSeparators(imagePath)).arg(tiles).arg(palName));
            if (!fromHellfire && level.hellfireCel != nullptr) {
                log.warn(QString("%1 is made for the level of Hellfire, select HELLFIRE.MPQ to get all of its tiles.").arg(level.image));
            }
        }
    }

    if (parts.dunFiles) {
        const QString diabloRoot = findGameFolder(folder, "levels");
        const QString hellfireRoot = hellfireFolder.isEmpty() ? QString() : findGameFolder(hellfireFolder, "nlevels");
        if (diabloRoot.isEmpty()) {
            fail(QString("No levels found in %1. %2").arg(folderName, usage));
        }
        if (!hellfireFolder.isEmpty() && hellfireRoot.isEmpty()) {
            fail(QString("No levels found in %1. Select HELLFIRE.MPQ or the folder it is extracted to.").arg(hellfireName));
        }
        const QString kitFolder = tiledKitFolder(output);
        if (copyDunFiles(diabloRoot, "levels", folderName, kitFolder, log) == 0) {
            log.warn(QString("No DUN files found in %1.").arg(folderName));
        }
        // the retail HELLFIRE.MPQ has none, but a mod may
        if (!hellfireRoot.isEmpty()) {
            copyDunFiles(hellfireRoot, "nlevels", hellfireName, kitFolder, log);
        }
    }

    D1Pal pal;
    pal.load(D1Pal::DEFAULT_PATH);
    if (parts.monsters) {
        const QString probe = monstersProbe(gameData);
        if (probe.isEmpty()) {
            fail(QString("The game data (%1) has no monster tiles.").arg(gameData.name));
        }
        const QString gameFolder = findGameFolder(folder, probe);
        if (gameFolder.isEmpty()) {
            fail(QString("No monster graphics found in %1. %2").arg(folderName, usage));
        }
        const QString imagePath = outputPath(QString(TiledTilesets::MONSTERS_NAME) + ".png");
        const TiledTilesetResult result = writeMonsterTileset(gameFolder, folderName, imagePath, gameData, &pal, 0, log);
        log.info(QString("Wrote %1: %2 monster(s), and the Tiled tileset %3.").arg(QDir::toNativeSeparators(imagePath)).arg(result.drawn).arg(QDir::toNativeSeparators(result.tsxPath)));
    }
    if (parts.objects) {
        const QString probe = objectsProbe(gameData);
        if (probe.isEmpty()) {
            fail(QString("The game data (%1) has no object tiles.").arg(gameData.name));
        }
        const QString gameFolder = findGameFolder(folder, probe);
        if (gameFolder.isEmpty()) {
            fail(QString("No object graphics found in %1. %2").arg(folderName, usage));
        }
        const QString imagePath = outputPath(QString(TiledTilesets::OBJECTS_NAME) + ".png");
        const TiledTilesetResult result = writeObjectTileset(gameFolder, folderName, imagePath, gameData, &pal, 0, log);
        log.info(QString("Wrote %1: %2 object(s), and the Tiled tileset %3.").arg(QDir::toNativeSeparators(imagePath)).arg(result.drawn).arg(QDir::toNativeSeparators(result.tsxPath)));
    }
}

D1Pal *paletteFor(const QString &path, const GameData &gameData, std::map<QString, std::unique_ptr<D1Pal>> &cache)
{
    QStringList candidates;
    if (QFileInfo(path).suffix().toLower() == "pcx") {
        candidates.append(path);
    }
    candidates += gameData.assetsFor(path).palettes;
    const QFileInfoList entries = QFileInfo(path).dir().entryInfoList(QDir::Files, QDir::Name | QDir::IgnoreCase);
    for (const QFileInfo &entry : entries) {
        if (entry.suffix().toLower() == "pal") {
            candidates.append(entry.filePath());
        }
    }
    candidates.append(D1Pal::DEFAULT_PATH);

    for (const QString &candidate : candidates) {
        const QString key = candidate.startsWith(':') ? candidate : QFileInfo(candidate).absoluteFilePath();
        auto it = cache.find(key);
        if (it == cache.end()) {
            auto pal = std::make_unique<D1Pal>();
            if (!pal->load(candidate)) {
                pal.reset();
            }
            it = cache.emplace(key, std::move(pal)).first;
        }
        if (it->second != nullptr) {
            return it->second.get();
        }
    }
    fail("Failed to load the built-in palette.");
}

bool isExportAllFile(const QString &path)
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    // the graphics, and the files of the tilesets next to their CEL
    return gfxTypeFromSuffix(suffix) != GfxType::None || suffix == "pcx" || suffix == "min" || suffix == "til" || suffix == "sol" || suffix == "amp";
}

ExportAllResult exportAll(const QString &inputFolder, const QString &inputName, const QString &outputFolder, const QString &extension, D1Pal *givenPal, const GameData &gameData, Log &log, const std::function<void(const ExportedFile &)> &exported)
{
    const QDir inputDir(QDir::cleanPath(QFileInfo(inputFolder).absoluteFilePath()));
    const QString outputRoot = QDir::cleanPath(QFileInfo(outputFolder).absoluteFilePath());
    if (outputRoot == inputDir.path()) {
        fail("The output folder must be different from the input folder.");
    }

    // the graphics of the input, not the ones of an earlier export into a folder inside it
    QStringList files;
    QDirIterator it(inputDir.path(), QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        const QString suffix = QFileInfo(path).suffix().toLower();
        if (path.startsWith(outputRoot + "/") || (gfxTypeFromSuffix(suffix) == GfxType::None && suffix != "pcx")) {
            continue;
        }
        files.append(path);
    }
    if (files.isEmpty()) {
        fail("No CEL, CL2, CLX or PCX files found in " + inputName);
    }
    const QCollator collator = naturalCollator();
    std::sort(files.begin(), files.end(), [&collator](const QString &a, const QString &b) { return collator.compare(a, b) < 0; });

    std::map<QString, std::unique_ptr<D1Pal>> palettes;

    ExportAllResult result;
    result.files = files.count();
    for (int i = 0; i < files.count(); i++) {
        step(log, i, files.count());
        const QString &path = files[i];
        ExportedFile file;
        file.relativePath = inputDir.relativeFilePath(path);
        // the extension of the graphic is kept, as files can differ only in it (e.g. a .cel and a .cl2)
        const QString outputBase = outputRoot + "/" + file.relativePath;
        try {
            D1Pal *pal = givenPal != nullptr ? givenPal : paletteFor(path, gameData, palettes);
            file.palette = pal;
            const QString outputPath = outputBase + "." + extension;

            if (isTilesetCel(path)) {
                Tileset tileset;
                tileset.load(path, pal, log);
                if (tileset.til.getTileCount() == 0) {
                    fail("The tileset has no tiles.");
                }
                const QImage sheet = tilesetSheet(tileset.min, tileset.til, false, SHEET_TILES_PER_LINE, [](int) { return TileOverlays(); });
                ensureWritable(outputPath);
                saveImage(sheet, outputPath, pal);
                file.kind = ExportedFile::Kind::Tileset;
                file.count = tileset.til.getTileCount();
                exported(file);
                result.sheets++;
                continue;
            }

            D1Gfx gfx;
            gfx.setPalette(pal);
            const GfxType type = gfxTypeFromSuffix(QFileInfo(path).suffix());
            if (type == GfxType::None) {
                if (!D1Pcx::load(gfx, path)) {
                    fail("Failed to load " + path);
                }
            } else {
                loadSprite(gfx, path, type);
            }
            file.count = gfx.getFrameCount();
            file.groups = gfx.getGroupCount();
            file.equalGroups = equalGroupSize(gfx) != 0;

            bool fitsFolder;
            const QString problem = sheetProblem(gfx, &fitsFolder);
            if (problem.isEmpty()) {
                const QImage sheet = spriteSheet(gfx, extension == "pcx");
                ensureWritable(outputPath);
                saveImage(sheet, outputPath, pal);
                file.kind = ExportedFile::Kind::Sheet;
                exported(file);
                result.sheets++;
            } else if (fitsFolder) {
                QList<int> emptyFrames;
                writeFrames(gfx, outputBase, path, extension, &emptyFrames);
                file.kind = ExportedFile::Kind::Folder;
                file.problem = problem;
                exported(file);
                result.folders++;
            } else {
                fail(problem);
            }
        } catch (const Canceled &) {
            throw;
        } catch (const Error &e) {
            log.warn(QString("%1: %2").arg(QDir::toNativeSeparators(file.relativePath), e.message()));
            result.failed++;
        }
    }
    return result;
}

std::unique_ptr<MpqArchive> extractMpq(const QString &mpqPath, const std::function<bool(const QString &)> &wanted, Log &log, int *extractedFiles, int *readErrors)
{
    auto archive = std::make_unique<MpqArchive>();
    QString error;
    if (!archive->open(mpqPath, error)) {
        fail(error);
    }
    QStringList files;
    for (const QString &file : archive->files()) {
        const QString suffix = QFileInfo(file).suffix().toLower();
        // the palettes and translations are needed to draw the graphics
        if (suffix == "pal" || suffix == "trn" || wanted(file)) {
            files.append(file);
        }
    }

    // in batches, to report the progress
    constexpr int BATCH_SIZE = 64;
    QStringList allReadErrors;
    for (int i = 0; i < files.count(); i += BATCH_SIZE) {
        step(log, i, files.count());
        QStringList batchReadErrors;
        if (!archive->extract(files.mid(i, BATCH_SIZE), batchReadErrors, error)) {
            fail(error);
        }
        allReadErrors += batchReadErrors;
    }
    for (const QString &readError : allReadErrors) {
        log.warn(readError);
    }
    *extractedFiles = files.count();
    *readErrors = allReadErrors.count();
    return archive;
}

std::unique_ptr<QTemporaryDir> mergeSources(const QStringList &sources, const std::function<bool(const QString &)> &wanted, Log &log, int *readErrors)
{
    auto merged = std::make_unique<QTemporaryDir>();
    if (!merged->isValid()) {
        fail("Failed to create a temporary folder: " + merged->errorString());
    }
    auto isWanted = [&wanted](const QString &file) {
        const QString suffix = QFileInfo(file).suffix().toLower();
        // the palettes and translations are needed to draw the graphics
        return suffix == "pal" || suffix == "trn" || wanted(file);
    };
    auto targetOf = [&merged](const QString &file) {
        const QString target = merged->path() + "/" + file.toLower();
        if (!QDir().mkpath(QFileInfo(target).absolutePath())) {
            fail(QString("Failed to create the folder of %1.").arg(QDir::toNativeSeparators(target)));
        }
        // the file of a source before is replaced
        QFile::remove(target);
        return target;
    };

    *readErrors = 0;
    for (const QString &source : sources) {
        step(log, 0, 1);
        if (QFileInfo(source).isDir()) {
            const QDir root(QDir::cleanPath(QFileInfo(source).absoluteFilePath()));
            QDirIterator it(root.path(), QDir::Files, QDirIterator::Subdirectories);
            while (it.hasNext()) {
                const QString path = it.next();
                const QString file = root.relativeFilePath(path);
                if (isWanted(file) && !QFile::copy(path, targetOf(file))) {
                    fail(QString("Failed to copy %1.").arg(QDir::toNativeSeparators(path)));
                }
            }
            continue;
        }
        if (!QFileInfo(source).isFile()) {
            fail("Input not found: " + QDir::toNativeSeparators(source));
        }
        if (!MpqArchive::isMpqPath(source)) {
            fail(QDir::toNativeSeparators(source) + " is not an MPQ archive.");
        }
        MpqArchive archive;
        QString error;
        if (!archive.open(source, error)) {
            fail(error);
        }
        QStringList files;
        for (const QString &file : archive.files()) {
            if (isWanted(file)) {
                files.append(file);
            }
        }
        for (int j = 0; j < files.count(); j++) {
            step(log, j, files.count());
            QByteArray data;
            if (!archive.readFile(files[j], data, error)) {
                log.warn(error);
                (*readErrors)++;
                continue;
            }
            const QString target = targetOf(files[j]);
            QFile output(target);
            if (!output.open(QIODevice::WriteOnly) || output.write(data) != data.size()) {
                fail(QString("Failed to write %1: %2").arg(QDir::toNativeSeparators(target), output.errorString()));
            }
        }
    }
    return merged;
}

} // namespace Convert
