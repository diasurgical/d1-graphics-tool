#include "cli.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <vector>

#include <QCollator>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QImage>
#include <QImageReader>
#include <QImageWriter>
#include <QPainter>
#include <QSet>
#include <QXmlStreamWriter>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "d1formats/d1amp.h"
#include "d1formats/d1cel.h"
#include "d1formats/d1celtileset.h"
#include "d1formats/d1cl2.h"
#include "d1formats/d1gfx.h"
#include "d1formats/d1gif.h"
#include "d1formats/d1image.h"
#include "d1formats/d1min.h"
#include "d1formats/d1pcx.h"
#include "d1formats/d1sol.h"
#include "d1formats/d1specials.h"
#include "d1formats/d1til.h"
#include "d1formats/d1trn.h"
#include "gamedata/gamedata.h"
#include "mpq/mpqarchive.h"
#include "palette/d1pal.h"
#include "palette/monstertrnvariants.h"
#include "tiledtilesets.h"
#include "widgets/leveltabframewidget.h"

namespace Cli {

namespace {

constexpr const char *COMMAND = "convert";
// width of a subtile in tileset-frames (every Diablo tileset uses 2)
constexpr int SUBTILE_WIDTH = 2;
// tiles per line of a tileset sheet (same as the grouped export of flat tiles in the GUI)
constexpr int SHEET_TILES_PER_LINE = 4;
// tiles per line of a sheet of 2.5D tiles (same as the grouped export of 2.5D tiles in the GUI)
constexpr int ISOMETRIC_SHEET_TILES_PER_LINE = 8;
// the MIN format stores the frame indices in 12 bits
constexpr int MAX_TILESET_FRAMES = 0x0FFF;
constexpr int DEFAULT_FRAME_DELAY = 50;

class CliError : public std::runtime_error {
public:
    explicit CliError(const QString &message)
        : std::runtime_error(message.toStdString())
    {
    }
};

[[noreturn]] void fail(const QString &message)
{
    throw CliError(message);
}

void print(FILE *stream, const QString &text)
{
    fputs(text.toLocal8Bit().constData(), stream);
    fputc('\n', stream);
    fflush(stream);
}

void info(const QString &text)
{
    print(stdout, text);
}

void warn(const QString &text)
{
    print(stderr, "Warning: " + text);
}

bool verboseOutput = false;

void messageHandler(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    (void)context;
    // the format classes log implementation details, only show those when asked for
    if (!verboseOutput && type != QtCriticalMsg && type != QtFatalMsg) {
        return;
    }
    print(stderr, message);
}

struct Options {
    QStringList inputs;
    QString output;
    QString palettePath;
    int groups = 0;
    int frames = 0;
    int columns = 0;
    QString format;
    bool noCelHeader = false;
    QString imageFormat;
    int frameDelay = DEFAULT_FRAME_DELAY;
    int tiles = 0;
    QString tilPath;
    QString solPath;
    QString ampPath;
    int subtileHeight = 0;
    bool isometric = false;
    QString specialsPath;
    QString specialsMapPath;
    bool monsters = false;
    bool objects = false;
    bool all = false;
    GameData gameData;
    // the MPQ given as input, which is extracted to a temporary folder that replaces it in inputs
    QString mpqInput;
    // the number of files of the MPQ that could not be read
    int mpqReadErrors = 0;
    // long names of the options given on the command line
    QStringList givenOptions;
};

// Reject options that have no effect in the selected conversion, so typos and misunderstandings do not go unnoticed
void rejectOptions(const Options &opts, const QStringList &allowed, const QString &conversion)
{
    for (const QString &name : opts.givenOptions) {
        if (name == "palette" || name == "verbose" || name == "game-data" || allowed.contains(name)) {
            continue;
        }
        fail(QString("--%1 can not be used when %2.").arg(name, conversion));
    }
}

enum class GfxType {
    None,
    Cel,
    Cl2,
    Clx,
};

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

// Determine the sprite type of the output, taking --format into account
GfxType outputGfxType(Options &opts)
{
    const QString suffix = QFileInfo(opts.output).suffix();
    const GfxType suffixType = gfxTypeFromSuffix(suffix);
    if (opts.format.isEmpty()) {
        return suffixType;
    }
    const GfxType type = gfxTypeFromSuffix(opts.format);
    if (type == GfxType::None) {
        fail("Unknown --format '" + opts.format + "', use cel, cl2 or clx.");
    }
    if (suffix.isEmpty()) {
        opts.output += "." + opts.format.toLower();
    } else if (suffixType != type) {
        fail("The extension of " + opts.output + " does not match --format " + opts.format + ".");
    }
    return type;
}

// The save functions of the format classes report errors with message boxes, which are not available here.
// Check up front that the file can be written so they do not run into that path.
void ensureWritable(const QString &path)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append)) {
        fail("Failed to open " + path + " for writing: " + file.errorString());
    }
}

std::unique_ptr<D1Pal> loadPalette(const Options &opts)
{
    auto pal = std::make_unique<D1Pal>();
    if (opts.palettePath.isEmpty()) {
        print(stderr, "No --palette given, using the default palette.");
        pal->load(D1Pal::DEFAULT_PATH);
    } else if (!pal->load(opts.palettePath)) {
        fail("Failed to load palette: " + opts.palettePath);
    }
    return pal;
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

// The palette is used to keep the palette indices in a PCX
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

// Image files of the inputs, folders are expanded to the images they contain in natural order (frame2 before frame10)
QStringList collectImageFiles(const QStringList &inputs)
{
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);

    QStringList files;
    for (const QString &input : inputs) {
        QFileInfo inputInfo(input);
        if (inputInfo.isDir()) {
            QStringList dirFiles;
            const QFileInfoList entries = QDir(input).entryInfoList(QDir::Files);
            for (const QFileInfo &entry : entries) {
                if (isReadableImage(entry.filePath())) {
                    dirFiles.append(entry.filePath());
                }
            }
            if (dirFiles.isEmpty()) {
                fail("No image files found in " + input);
            }
            std::sort(dirFiles.begin(), dirFiles.end(), [&collator](const QString &a, const QString &b) {
                return collator.compare(QFileInfo(a).fileName(), QFileInfo(b).fileName()) < 0;
            });
            files += dirFiles;
        } else if (inputInfo.isFile()) {
            if (!isReadableImage(input)) {
                fail("Unsupported image format: " + input);
            }
            files.append(input);
        } else {
            fail("Input not found: " + input);
        }
    }
    return files;
}

QList<QImage> splitSheet(const QImage &sheet, const Options &opts)
{
    int columns = opts.columns;
    if (columns == 0) {
        if (opts.groups != 0) {
            if (opts.frames % opts.groups != 0) {
                fail(QString("%1 frames can not be split equally in %2 groups.").arg(opts.frames).arg(opts.groups));
            }
            columns = opts.frames / opts.groups; // one row per group
        } else {
            columns = opts.frames; // one row
        }
    }
    const int rows = (opts.frames + columns - 1) / columns;
    if (sheet.width() % columns != 0 || sheet.height() % rows != 0) {
        fail(QString("The %1x%2 sheet can not be split into %3 column(s) and %4 row(s) of equally sized frames.")
                 .arg(sheet.width())
                 .arg(sheet.height())
                 .arg(columns)
                 .arg(rows));
    }
    const int frameWidth = sheet.width() / columns;
    const int frameHeight = sheet.height() / rows;

    QList<QImage> frames;
    for (int i = 0; i < opts.frames; i++) {
        frames.append(sheet.copy((i % columns) * frameWidth, (i / columns) * frameHeight, frameWidth, frameHeight));
    }
    return frames;
}

// Image of a frame, a null image for empty frames
// Indexed images keep the palette indices of the frame (used for PCX)
QImage frameImage(D1Gfx &gfx, int frameIndex, bool indexed = false)
{
    if (gfx.getFrameWidth(frameIndex) == 0 || gfx.getFrameHeight(frameIndex) == 0) {
        return QImage();
    }
    return indexed ? gfx.getFrameIndexedImage(frameIndex) : gfx.getFrameImage(frameIndex);
}

// Number of frames per group, 0 if the groups have different sizes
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

void saveSprite(D1Gfx &gfx, const QString &path, GfxType type, std::optional<bool> celHeader)
{
    ensureWritable(path);
    bool success;
    switch (type) {
    case GfxType::Cel:
        if (celHeader) {
            gfx.setHasHeader(*celHeader);
        }
        success = D1Cel::save(gfx, path);
        break;
    case GfxType::Cl2:
        success = D1Cl2::save(gfx, false, path);
        break;
    default:
        success = D1Cl2::save(gfx, true, path);
        break;
    }
    if (!success) {
        fail("Failed to write " + path);
    }
}

void regroup(D1Gfx &gfx, int groups)
{
    if (groups == 0) {
        return;
    }
    if (gfx.getFrameCount() % groups != 0) {
        fail(QString("%1 frames can not be split equally in %2 groups.").arg(gfx.getFrameCount()).arg(groups));
    }
    gfx.regroupFrames(groups);
}

void imagesToSprite(Options &opts)
{
    rejectOptions(opts, { "groups", "frames", "columns", "format", "no-cel-header" }, "converting images to a sprite");

    const GfxType type = outputGfxType(opts);
    if (type == GfxType::None) {
        fail("The output must be a .cel, .cl2 or .clx file (or use --format).");
    }
    if (opts.noCelHeader && type != GfxType::Cel) {
        fail("--no-cel-header only applies to CEL output.");
    }
    if (opts.columns != 0 && opts.frames == 0) {
        fail("--columns requires --frames.");
    }

    const QStringList files = collectImageFiles(opts.inputs);
    QList<QImage> images;
    if (opts.frames != 0) {
        if (files.count() != 1) {
            fail("--frames requires a single sheet image as input.");
        }
        QList<QImage> sheets = readImages(files[0]);
        if (sheets.count() != 1) {
            fail("--frames requires a still image, " + files[0] + " is animated.");
        }
        images = splitSheet(sheets[0], opts);
    } else {
        for (const QString &file : files) {
            images += readImages(file);
        }
    }

    std::unique_ptr<D1Pal> pal = loadPalette(opts);
    D1Gfx gfx;
    gfx.setPalette(pal.get());
    for (const QImage &image : images) {
        gfx.insertFrame(gfx.getFrameCount(), image);
    }
    regroup(gfx, opts.groups);

    saveSprite(gfx, opts.output, type, !opts.noCelHeader);
    info(QString("Wrote %1: %2 frame(s) in %3 group(s).").arg(opts.output).arg(gfx.getFrameCount()).arg(gfx.getGroupCount()));
}

void spriteToSprite(Options &opts, D1Gfx &gfx, GfxType type)
{
    rejectOptions(opts, { "groups", "format", "no-cel-header" }, "converting between sprite formats");

    if (opts.noCelHeader && type != GfxType::Cel) {
        fail("--no-cel-header only applies to CEL output.");
    }
    regroup(gfx, opts.groups);

    std::optional<bool> celHeader;
    if (opts.noCelHeader) {
        celHeader = false;
    }
    saveSprite(gfx, opts.output, type, celHeader);
    info(QString("Wrote %1: %2 frame(s) in %3 group(s).").arg(opts.output).arg(gfx.getFrameCount()).arg(gfx.getGroupCount()));
}

// The extension of --image-format (default: png)
QString imageExtension(const Options &opts)
{
    const QString extension = opts.imageFormat.isEmpty() ? QString("png") : opts.imageFormat.toLower();
    if (!isWritableImageSuffix(extension)) {
        fail("Unsupported --image-format: " + opts.imageFormat);
    }
    return extension;
}

// Write every frame of the sprite as an image to the folder, empty frames as 1x1 transparent images
// Returns the names of the files written and the (0-based) indices of the empty frames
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

void spriteToFolder(Options &opts, D1Gfx &gfx, const QString &inputPath)
{
    rejectOptions(opts, { "image-format" }, "converting a sprite to a folder of images");

    const QString extension = imageExtension(opts);
    QList<int> emptyFrames;
    const QSet<QString> written = writeFrames(gfx, opts.output, inputPath, extension, &emptyFrames);
    for (int i : emptyFrames) {
        warn(QString("Frame %1 is empty, it is written as a 1x1 transparent image.").arg(i + 1));
    }

    QDir dir(opts.output);
    int otherImages = 0;
    const QFileInfoList entries = dir.entryInfoList(QDir::Files);
    for (const QFileInfo &entry : entries) {
        if (!written.contains(entry.fileName()) && isReadableImage(entry.filePath())) {
            otherImages++;
        }
    }
    if (otherImages != 0) {
        warn(QString("%1 contains %2 other image file(s), they would be included when converting the folder back.").arg(opts.output).arg(otherImages));
    }

    info(QString("Wrote %1 frame(s) to %2.").arg(gfx.getFrameCount()).arg(opts.output));
    if (gfx.getGroupCount() > 1) {
        info(QString("The sprite has %1 groups, convert it back with --groups %1.").arg(gfx.getGroupCount()));
    }
}

void spriteToAnimation(Options &opts, D1Gfx &gfx)
{
    rejectOptions(opts, { "frame-delay" }, "converting a sprite to an animated GIF");

    int width = 0;
    int height = 0;
    for (int i = 0; i < gfx.getFrameCount(); i++) {
        width = std::max(gfx.getFrameWidth(i), width);
        height = std::max(gfx.getFrameHeight(i), height);
    }
    if (width == 0 || height == 0) {
        fail("The sprite has no visible frames.");
    }

    QList<QImage> images;
    for (int i = 0; i < gfx.getFrameCount(); i++) {
        // frames of different sizes are aligned to the bottom-left corner, like the game draws them
        QImage image(width, height, QImage::Format_ARGB32);
        image.fill(Qt::transparent);
        QImage frame = frameImage(gfx, i);
        if (!frame.isNull()) {
            QPainter painter(&image);
            painter.drawImage(0, height - frame.height(), frame);
        }
        images.append(image);
    }

    if (!D1Gif::save(opts.output, images, opts.frameDelay)) {
        fail("Failed to write " + opts.output);
    }
    info(QString("Wrote %1: %2 frame(s).").arg(opts.output).arg(gfx.getFrameCount()));
    if (gfx.getGroupCount() > 1) {
        info(QString("The sprite has %1 groups, convert it back with --groups %1.").arg(gfx.getGroupCount()));
    }
}

// Why the sprite can not be written as a sheet, empty if it can
// fitsFolder tells whether the frames could be written to a folder instead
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

// The frames of the sprite in a sheet with one row per group, sheetProblem() must have returned no problem
// An indexed sheet keeps the palette indices of the frames (for a PCX)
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

void spriteToSheet(Options &opts, D1Gfx &gfx)
{
    rejectOptions(opts, { }, "converting a sprite to a sheet");

    bool fitsFolder;
    const QString problem = sheetProblem(gfx, &fitsFolder);
    if (!problem.isEmpty()) {
        fail(fitsFolder ? problem + " Convert it to a folder instead." : problem);
    }

    // a PCX keeps the palette indices of the frames
    const QImage sheet = spriteSheet(gfx, QFileInfo(opts.output).suffix().toLower() == "pcx");
    const int width = sheet.width() / equalGroupSize(gfx);
    const int height = sheet.height() / gfx.getGroupCount();
    saveImage(sheet, opts.output, gfx.getPalette());
    info(QString("Wrote %1: %2 frame(s) of %3x%4 in %5 group(s).").arg(opts.output).arg(gfx.getFrameCount()).arg(width).arg(height).arg(gfx.getGroupCount()));
    QString back = QString("--frames %1").arg(gfx.getFrameCount());
    if (gfx.getGroupCount() > 1) {
        back += QString(" --groups %1").arg(gfx.getGroupCount());
    }
    info("Convert it back with " + back + ".");
}

void convertSprite(Options &opts, GfxType inputType)
{
    const QString inputPath = opts.inputs[0];
    const GfxType outputType = outputGfxType(opts);

    D1Gfx gfx;
    loadSprite(gfx, inputPath, inputType);

    if (outputType != GfxType::None) {
        spriteToSprite(opts, gfx, outputType);
        return;
    }

    std::unique_ptr<D1Pal> pal = loadPalette(opts);
    gfx.setPalette(pal.get());

    const QFileInfo outputInfo(opts.output);
    const QString suffix = outputInfo.suffix().toLower();
    if (outputInfo.isDir() || suffix.isEmpty()) {
        spriteToFolder(opts, gfx, inputPath);
    } else if (suffix == "gif") {
        spriteToAnimation(opts, gfx);
    } else if (isWritableImageSuffix(suffix)) {
        spriteToSheet(opts, gfx);
    } else {
        fail("Unsupported output format: " + opts.output);
    }
}

// A level CEL with the .min/.til/.sol files next to it
struct Tileset {
    D1Gfx gfx;
    D1Sol sol;
    D1Min min;
    D1Til til;

    void load(const QString &celPath, D1Pal *pal)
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
            warn(QString("%1 refers to %2 frame(s) that %3 does not have, they are left empty.").arg(QDir::toNativeSeparators(minPath)).arg(missingFrames).arg(QDir::toNativeSeparators(celPath)));
        }
    }
};

bool isTilesetCel(const QString &path)
{
    return gfxTypeFromSuffix(QFileInfo(path).suffix()) == GfxType::Cel
        && QFileInfo::exists(siblingPath(path, "min"))
        && QFileInfo::exists(siblingPath(path, "til"))
        && QFileInfo::exists(siblingPath(path, "sol"));
}

// The tiles of the tileset in a sheet, flat (four subtiles side by side) or as they look in game (isometric)
// The same layouts as the grouped exports of flat and 2.5D tiles in the GUI
QImage tilesetSheet(Tileset &tileset, bool isometric, int columns, const std::function<TileOverlays(int)> &tileOverlays)
{
    const int tileCount = tileset.til.getTileCount();
    const int subtileWidth = tileset.min.getSubtileWidth() * MICRO_WIDTH;
    const int subtileHeight = tileset.min.getSubtileHeight() * MICRO_HEIGHT;
    const int tileWidth = isometric ? subtileWidth * TILE_WIDTH : subtileWidth * TILE_SIZE;
    const int tileHeight = isometric ? subtileHeight + subtileWidth / 2 : subtileHeight;
    const int rows = (tileCount + columns - 1) / columns;
    QImage sheet(tileWidth * columns, tileHeight * rows, QImage::Format_ARGB32);
    sheet.fill(Qt::transparent);
    QPainter painter(&sheet);
    for (int i = 0; i < tileCount; i++) {
        const TileOverlays overlays = tileOverlays(i);
        painter.drawImage((i % columns) * tileWidth, (i / columns) * tileHeight, isometric ? tileset.til.getTileImage(i, overlays) : tileset.til.getFlatTileImage(i, overlays));
    }
    painter.end();
    return sheet;
}

void tilesetToSheet(Options &opts)
{
    rejectOptions(opts, { "columns", "isometric", "specials", "specials-map" }, "converting a tileset to an image");

    const QString celPath = opts.inputs[0];

    QString outputPath = opts.output;
    const QFileInfo outputInfo(outputPath);
    if (outputInfo.isDir() || outputInfo.suffix().isEmpty()) {
        QDir dir(outputPath);
        if (!dir.mkpath(".")) {
            fail("Failed to create folder " + outputPath);
        }
        outputPath = dir.filePath(QFileInfo(celPath).completeBaseName() + ".png");
    } else if (gfxTypeFromSuffix(outputInfo.suffix()) != GfxType::None) {
        fail(celPath + " is a tileset (it has .min/.til/.sol files next to it), it can only be converted to an image.");
    } else if (!isWritableImageSuffix(outputInfo.suffix())) {
        fail("Unsupported output format: " + outputPath);
    }

    std::unique_ptr<D1Pal> pal = loadPalette(opts);
    Tileset tileset;
    tileset.load(celPath, pal.get());
    D1Min &min = tileset.min;
    D1Til &til = tileset.til;
    const QString tilPath = siblingPath(celPath, "til");

    const int tileCount = til.getTileCount();
    if (tileCount == 0) {
        fail("The tileset has no tiles.");
    }
    const bool reversible = !opts.isometric && opts.specialsPath.isEmpty();
    if (reversible && min.getSubtileWidth() != SUBTILE_WIDTH) {
        warn("The subtiles of the tileset are not 2 frames wide, the sheet can not be converted back to a tileset.");
    }

    // the frames the game draws over the subtiles
    D1Gfx specialGfx;
    specialGfx.setPalette(pal.get());
    D1Specials specials;
    if (!opts.specialsMapPath.isEmpty() && opts.specialsPath.isEmpty()) {
        fail("--specials-map requires --specials, the special CEL with the frames to draw.");
    }
    if (!opts.specialsPath.isEmpty()) {
        if (!opts.specialsMapPath.isEmpty()) {
            QString error;
            if (!D1Specials::load(opts.specialsMapPath, specials, error)) {
                fail(error);
            }
        } else if (!opts.gameData.specialsFor(celPath, specials)) {
            fail("The game data (" + opts.gameData.name + ") has no special frames for " + QFileInfo(celPath).fileName() + ". Use --specials-map to tell which subtiles get which frames.");
        }
        OpenAsParam specialParams;
        specialParams.celFilePath = opts.specialsPath;
        specialParams.celWidth = D1Specials::FRAME_WIDTH;
        if (!D1Cel::load(specialGfx, opts.specialsPath, specialParams)) {
            fail("Failed to load " + opts.specialsPath);
        }
    }
    int droppedSpecials = 0;
    int missingSpecials = 0;
    auto tileOverlays = [&](int tileIndex) {
        TileOverlays overlays;
        if (opts.specialsPath.isEmpty()) {
            return overlays;
        }
        const std::array<int, TILE_SIZE> frames = specials.tileFrames(til.getSubtileIndices(tileIndex), &droppedSpecials);
        for (int i = 0; i < TILE_SIZE; i++) {
            if (frames[i] < 0) {
                continue;
            }
            if (frames[i] >= specialGfx.getFrameCount()) {
                missingSpecials++;
                continue;
            }
            overlays[i] = specialGfx.getFrameImage(frames[i]);
        }
        return overlays;
    };

    const int columns = opts.columns != 0 ? opts.columns : (opts.isometric ? ISOMETRIC_SHEET_TILES_PER_LINE : SHEET_TILES_PER_LINE);
    const QImage sheet = tilesetSheet(tileset, opts.isometric, columns, tileOverlays);
    const int tileWidth = sheet.width() / columns;
    const int tileHeight = sheet.height() / ((tileCount + columns - 1) / columns);

    if (missingSpecials != 0) {
        warn(QString("%1 has only %2 frame(s), %3 special frame(s) are left out.").arg(opts.specialsPath).arg(specialGfx.getFrameCount()).arg(missingSpecials));
    }
    if (droppedSpecials != 0) {
        info(QString("%1 special frame(s) that fall on neighbouring tiles are left out.").arg(droppedSpecials));
    }

    saveImage(sheet, outputPath, pal.get());
    info(QString("Wrote %1: %2 tile(s) of %3x%4px, subtiles are %5 frames high.").arg(outputPath).arg(tileCount).arg(tileWidth).arg(tileHeight).arg(min.getSubtileHeight()));
    if (reversible) {
        info(QString("Convert it back with --til %1 to keep the subtile numbering, or with --tiles %2 to renumber the subtiles.").arg(QDir::toNativeSeparators(tilPath)).arg(tileCount));
    } else if (!opts.isometric) {
        info("The special frames are part of the subtiles in the sheet, converting it back would add them to the tileset.");
    }
}

// Write a Tiled tileset (.tsx) for a sheet of equally sized tiles, the tiles are named after tileNames (unnamed if empty)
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

// The input as given on the command line
QString inputName(const Options &opts)
{
    return !opts.mpqInput.isEmpty() ? opts.mpqInput : opts.inputs[0];
}

// A folder of the input for messages, the MPQ instead of the folder it is extracted to
QString folderName(const Options &opts, const QString &folder)
{
    return !opts.mpqInput.isEmpty() ? opts.mpqInput : folder;
}

// Extract the files of an MPQ given as the single input to a temporary folder, which replaces it as the input, so the
// conversions of the folder of an extracted MPQ work on it. The folder is removed with the returned archive.
std::unique_ptr<MpqArchive> extractMpqInput(Options &opts, const std::function<bool(const QString &)> &wanted)
{
    if (opts.inputs.count() != 1 || !QFileInfo(opts.inputs[0]).isFile() || !MpqArchive::isMpqPath(opts.inputs[0])) {
        return nullptr;
    }
    auto archive = std::make_unique<MpqArchive>();
    QString error;
    if (!archive->open(opts.inputs[0], error)) {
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
    QStringList readErrors;
    if (!archive->extract(files, readErrors, error)) {
        fail(error);
    }
    for (const QString &readError : readErrors) {
        warn(readError);
    }
    opts.mpqReadErrors = readErrors.count();
    if (verboseOutput) {
        info(QString("Extracted %1 file(s) of %2 to %3.").arg(files.count()).arg(opts.inputs[0], QDir::toNativeSeparators(archive->extractFolder())));
    }
    opts.mpqInput = opts.inputs[0];
    opts.inputs[0] = archive->extractFolder();
    return archive;
}

// The folder of the extracted MPQ for --<kind> (monsters or objects), which the paths of the game data are relative to:
// the input if it holds probe, or else its parent, so both the folder of the extracted MPQ and its <kind> folder are
// accepted
QString gameFolder(const Options &opts, const QString &kind, const QString &probe)
{
    const QString usage = QString("--%1 takes DIABDAT.MPQ or the folder of the extracted DIABDAT.MPQ (or its %1 folder) as input.").arg(kind);
    if (opts.inputs.count() != 1 || !QFileInfo(opts.inputs[0]).isDir()) {
        fail(usage);
    }
    const QString suffix = QFileInfo(opts.output).suffix().toLower();
    if (suffix == "gif" || !isWritableImageSuffix(suffix)) {
        fail(QString("The output of --%1 must be an image, e.g. %1.png.").arg(kind));
    }
    if (probe.isEmpty()) {
        fail(QString("The game data (%1) has no %2 tiles.").arg(opts.gameData.name, kind.left(kind.size() - 1)));
    }
    QString folder = QDir::cleanPath(QFileInfo(opts.inputs[0]).absoluteFilePath());
    if (resolvePath(folder, probe).isEmpty()) {
        folder = QFileInfo(folder).absolutePath();
    }
    if (resolvePath(folder, probe).isEmpty()) {
        fail(QString("No %1 graphics found in %2, %3").arg(kind.left(kind.size() - 1), inputName(opts), usage));
    }
    return folder;
}

// Draw a sprite frame at the bottom center of a cell of a Tiled tileset, which is where Tiled anchors tile objects on
// isometric maps, the game draws the sprites of monsters and objects centered on their tile the same way
void drawInCell(QPainter &painter, const QRect &cell, const QImage &frame, const QString &name)
{
    if (frame.width() > cell.width() || frame.height() > cell.height()) {
        warn(QString("The %1x%2 frame of %3 is cropped to the %4x%5 tile.").arg(frame.width()).arg(frame.height()).arg(name).arg(cell.width()).arg(cell.height()));
    }
    painter.setClipRect(cell);
    painter.drawImage(cell.x() + (cell.width() - frame.width()) / 2, cell.bottom() + 1 - frame.height(), frame);
}

// The monster tileset of the Tiled setup in diasurgical/modding-tools, from the monster graphics of the game
void monstersToTileset(Options &opts)
{
    rejectOptions(opts, { "monsters", "columns" }, "writing the monster tileset");
    const QList<GameData::TiledMonster> &monsters = opts.gameData.tiledMonsters;
    const QString folder = gameFolder(opts, "monsters", monsters.isEmpty() ? QString() : opts.gameData.findMonster(monsters[0].monster)->sprite + "n.cl2");

    std::unique_ptr<D1Pal> pal = loadPalette(opts);

    using TiledTilesets::MONSTER_CELL_SIZE;
    const int columns = opts.columns != 0 ? opts.columns : TiledTilesets::MONSTER_COLUMNS;
    const int rows = (monsters.count() + columns - 1) / columns;
    QImage sheet(MONSTER_CELL_SIZE * columns, MONSTER_CELL_SIZE * rows, QImage::Format_ARGB32);
    sheet.fill(Qt::transparent);
    QPainter painter(&sheet);

    QStringList names;
    int missing = 0;
    for (int i = 0; i < monsters.count(); i++) {
        const QString &name = monsters[i].name;
        const GameData::Monster &monster = *opts.gameData.findMonster(monsters[i].monster);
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
            warn(QString("%1 not found in %2, the tile of %3 is left empty.").arg(monster.sprite + "n.cl2", folderName(opts, folder), name));
            missing++;
            continue;
        }
        D1Gfx gfx;
        loadSprite(gfx, spritePath, GfxType::Cl2);

        std::unique_ptr<D1Trn> trn;
        if (!monster.trn.isEmpty()) {
            const QString trnPath = resolvePath(folder, monster.trn);
            if (trnPath.isEmpty()) {
                warn(QString("%1 not found in %2, %3 is drawn without it.").arg(monster.trn, folderName(opts, folder), name));
            } else {
                trn = std::make_unique<D1Trn>(pal.get(), true);
                if (!trn->load(trnPath)) {
                    fail("Failed to load " + trnPath);
                }
            }
        }
        gfx.setPalette(trn != nullptr ? trn->getResultingPalette() : pal.get());

        const QImage frame = gfx.getGroupCount() != 0 ? frameImage(gfx, gfx.getGroupFrameIndices(0).first) : QImage();
        if (frame.isNull()) {
            warn(QString("The first frame of %1 is empty, the tile of %2 is left empty.").arg(spritePath, name));
            missing++;
            continue;
        }
        drawInCell(painter, QRect((i % columns) * MONSTER_CELL_SIZE, (i / columns) * MONSTER_CELL_SIZE, MONSTER_CELL_SIZE, MONSTER_CELL_SIZE), frame, name);
    }
    painter.end();

    saveImage(sheet, opts.output, pal.get());
    const QString tsxPath = siblingPath(opts.output, "tsx");
    writeTiledTileset(tsxPath, TiledTilesets::MONSTERS_NAME, opts.output, sheet.size(), MONSTER_CELL_SIZE, columns, names);
    info(QString("Wrote %1: %2 monster(s) in %3x%3 tiles, and the Tiled tileset %4.").arg(opts.output).arg(monsters.count() - missing).arg(MONSTER_CELL_SIZE).arg(tsxPath));
}

// The object tileset of the Tiled setup in diasurgical/modding-tools, from the object graphics of the game
void objectsToTileset(Options &opts)
{
    rejectOptions(opts, { "objects", "columns" }, "writing the object tileset");
    const QList<GameData::TiledObject> &objects = opts.gameData.tiledObjects;
    // the first tile with graphics tells whether the input holds the objects
    auto firstSprite = std::find_if(objects.begin(), objects.end(), [](const GameData::TiledObject &object) { return !object.sprite.isEmpty(); });
    const QString folder = gameFolder(opts, "objects", firstSprite != objects.end() ? firstSprite->sprite : QString());

    std::unique_ptr<D1Pal> pal = loadPalette(opts);

    using TiledTilesets::OBJECT_CELL_SIZE;
    const int columns = opts.columns != 0 ? opts.columns : TiledTilesets::OBJECT_COLUMNS;
    const int rows = (objects.count() + columns - 1) / columns;
    QImage sheet(OBJECT_CELL_SIZE * columns, OBJECT_CELL_SIZE * rows, QImage::Format_ARGB32);
    sheet.fill(Qt::transparent);
    QPainter painter(&sheet);

    QStringList names;
    int drawn = 0;
    for (int i = 0; i < objects.count(); i++) {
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
            warn(QString("%1 not found in %2, the tile of %3 is left empty.").arg(object.sprite, folderName(opts, folder), object.name));
            continue;
        }
        D1Gfx gfx;
        loadSprite(gfx, spritePath, GfxType::Cel);
        gfx.setPalette(pal.get());

        const QImage frame = object.frame <= gfx.getFrameCount() ? frameImage(gfx, object.frame - 1) : QImage();
        if (frame.isNull()) {
            warn(QString("Frame %1 of %2 is missing or empty, the tile of %3 is left empty.").arg(object.frame).arg(spritePath, object.name));
            continue;
        }
        drawInCell(painter, cell, frame, object.name);
        drawn++;
    }
    painter.end();

    saveImage(sheet, opts.output, pal.get());
    const QString tsxPath = siblingPath(opts.output, "tsx");
    writeTiledTileset(tsxPath, TiledTilesets::OBJECTS_NAME, opts.output, sheet.size(), OBJECT_CELL_SIZE, columns, names);
    info(QString("Wrote %1: %2 object(s) in %3x%3 tiles, and the Tiled tileset %4.").arg(opts.output).arg(drawn).arg(OBJECT_CELL_SIZE).arg(tsxPath));
}

// The palette a file is shown with in the GUI: the one of the PCX itself, or else the first one the game data lists
// for the file, or else the first one in its folder, or else the built-in one. Loaded palettes are kept in the cache,
// failed ones as null.
D1Pal *paletteFor(const QString &path, const GameData &gameData, std::map<QString, std::unique_ptr<D1Pal>> &cache)
{
    QStringList candidates;
    if (QFileInfo(path).suffix().toLower() == "pcx") {
        candidates.append(path);
    }
    candidates += gameData.assetsFor(path).palettes;
    QStringList folderPalettes;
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

// Every graphic of a folder (e.g. the extracted DIABDAT.MPQ) as images, in the same folder structure
void allToImages(Options &opts)
{
    rejectOptions(opts, { "all", "image-format" }, "exporting all graphics");

    if (opts.inputs.count() != 1 || !QFileInfo(opts.inputs[0]).isDir()) {
        fail("--all takes a folder or an MPQ as input, e.g. DIABDAT.MPQ or the folder of the extracted DIABDAT.MPQ.");
    }
    const QString extension = imageExtension(opts);
    const QDir inputDir(QDir::cleanPath(QFileInfo(opts.inputs[0]).absoluteFilePath()));
    const QString outputRoot = QDir::cleanPath(QFileInfo(opts.output).absoluteFilePath());
    if (QFileInfo(outputRoot).exists() && !QFileInfo(outputRoot).isDir()) {
        fail("The output of --all must be a folder, " + opts.output + " is a file.");
    }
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
        fail("No CEL, CL2, CLX or PCX files found in " + inputName(opts));
    }
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(files.begin(), files.end(), [&collator](const QString &a, const QString &b) { return collator.compare(a, b) < 0; });

    std::unique_ptr<D1Pal> givenPal;
    if (!opts.palettePath.isEmpty()) {
        givenPal = loadPalette(opts);
    }
    std::map<QString, std::unique_ptr<D1Pal>> palettes;
    auto paletteName = [&](D1Pal *pal) {
        const QString path = pal->getFilePath();
        return path.startsWith(':') ? QString("the built-in palette") : QDir::toNativeSeparators(inputDir.relativeFilePath(path));
    };

    int sheets = 0;
    int folders = 0;
    int failed = 0;
    for (const QString &path : files) {
        const QString relativePath = inputDir.relativeFilePath(path);
        // the extension of the graphic is kept, as files can differ only in it (e.g. a .cel and a .cl2)
        const QString outputBase = outputRoot + "/" + relativePath;
        try {
            D1Pal *pal = givenPal != nullptr ? givenPal.get() : paletteFor(path, opts.gameData, palettes);
            const QString outputPath = outputBase + "." + extension;

            if (isTilesetCel(path)) {
                Tileset tileset;
                tileset.load(path, pal);
                if (tileset.til.getTileCount() == 0) {
                    fail("The tileset has no tiles.");
                }
                const QImage sheet = tilesetSheet(tileset, false, SHEET_TILES_PER_LINE, [](int) { return TileOverlays(); });
                ensureWritable(outputPath);
                saveImage(sheet, outputPath, pal);
                info(QString("%1: %2 tile(s) with %3, convert back with --til %4.").arg(QDir::toNativeSeparators(relativePath)).arg(tileset.til.getTileCount()).arg(paletteName(pal), QDir::toNativeSeparators(inputDir.relativeFilePath(siblingPath(path, "til")))));
                sheets++;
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

            bool fitsFolder;
            const QString problem = sheetProblem(gfx, &fitsFolder);
            QString back = QString("--frames %1").arg(gfx.getFrameCount());
            if (gfx.getGroupCount() > 1) {
                back += QString(" --groups %1").arg(gfx.getGroupCount());
            }
            if (problem.isEmpty()) {
                const QImage sheet = spriteSheet(gfx, extension == "pcx");
                ensureWritable(outputPath);
                saveImage(sheet, outputPath, pal);
                info(QString("%1: %2 frame(s) in %3 group(s) with %4, convert back with %5.").arg(QDir::toNativeSeparators(relativePath)).arg(gfx.getFrameCount()).arg(gfx.getGroupCount()).arg(paletteName(pal), back));
                sheets++;
            } else if (fitsFolder) {
                QList<int> emptyFrames;
                writeFrames(gfx, outputBase, path, extension, &emptyFrames);
                // the folder converts back to equally sized groups only
                QString hint;
                if (gfx.getGroupCount() > 1 && equalGroupSize(gfx) != 0) {
                    hint = QString(" Convert it back with --groups %1.").arg(gfx.getGroupCount());
                }
                info(QString("%1: %2 frame(s) in %3 group(s) with %4, written to a folder. %5%6")
                         .arg(QDir::toNativeSeparators(relativePath))
                         .arg(gfx.getFrameCount())
                         .arg(gfx.getGroupCount())
                         .arg(paletteName(pal), problem, hint));
                folders++;
            } else {
                fail(problem);
            }
        } catch (const CliError &e) {
            warn(QString("%1: %2").arg(QDir::toNativeSeparators(relativePath), e.what()));
            failed++;
        }
    }

    info(QString("Wrote %1 sheet(s) and %2 folder(s) of frames to %3.").arg(sheets).arg(folders).arg(opts.output));
    if (failed != 0) {
        fail(QString("%1 of %2 file(s) could not be exported.").arg(failed).arg(files.count()));
    }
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

void sheetToTileset(Options &opts)
{
    rejectOptions(opts, { "tiles", "til", "sol", "amp", "subtile-height", "format" }, "converting a sheet to a tileset");

    if (opts.tiles != 0 && !opts.tilPath.isEmpty()) {
        fail("Use either --tiles or --til, not both.");
    }
    if (outputGfxType(opts) != GfxType::Cel) {
        fail("A tileset must be written to a .cel file.");
    }
    if (opts.inputs.count() != 1 || !QFileInfo(opts.inputs[0]).isFile()) {
        fail("Converting to a tileset takes a single sheet image as input.");
    }
    const QString sheetPath = opts.inputs[0];
    if (!isReadableImage(sheetPath)) {
        fail("Unsupported image format: " + sheetPath);
    }
    QList<QImage> sheets = readImages(sheetPath);
    if (sheets.count() != 1) {
        fail(sheetPath + " is animated, a tileset sheet must be a still image.");
    }
    const QImage sheet = sheets[0].convertToFormat(QImage::Format_ARGB32);

    // the tiles of the sheet
    const bool keepNumbering = !opts.tilPath.isEmpty();
    D1Til refTil;
    int tileCount = opts.tiles;
    QString solPath = opts.solPath;
    QString ampPath = opts.ampPath;
    if (keepNumbering) {
        if (!refTil.load(opts.tilPath, nullptr)) {
            fail("Failed to load " + opts.tilPath);
        }
        tileCount = refTil.getTileCount();
        if (solPath.isEmpty() && QFileInfo::exists(siblingPath(opts.tilPath, "sol"))) {
            solPath = siblingPath(opts.tilPath, "sol");
        }
        if (ampPath.isEmpty() && QFileInfo::exists(siblingPath(opts.tilPath, "amp"))) {
            ampPath = siblingPath(opts.tilPath, "amp");
        }
    } else if (!solPath.isEmpty()) {
        fail("--sol requires --til, the subtiles are renumbered otherwise.");
    }
    if (tileCount <= 0) {
        fail("The tileset needs at least one tile.");
    }

    // layout of the sheet
    const int subtileWidth = SUBTILE_WIDTH * MICRO_WIDTH;
    const int tileWidth = subtileWidth * TILE_WIDTH * TILE_HEIGHT;
    if (sheet.width() % tileWidth != 0) {
        fail(QString("The sheet must be a multiple of %1px wide (a flat tile is 4 subtiles side by side), %2 is %3px wide.").arg(tileWidth).arg(sheetPath).arg(sheet.width()));
    }
    const int columns = sheet.width() / tileWidth;
    const int rows = (tileCount + columns - 1) / columns;
    int tileHeight;
    if (opts.subtileHeight != 0) {
        tileHeight = opts.subtileHeight * MICRO_HEIGHT;
        if (sheet.height() != rows * tileHeight) {
            fail(QString("%1 tile(s) of %2x%3px in %4 column(s) need a %5x%6px sheet, %7 is %8x%9px.")
                     .arg(tileCount)
                     .arg(tileWidth)
                     .arg(tileHeight)
                     .arg(columns)
                     .arg(columns * tileWidth)
                     .arg(rows * tileHeight)
                     .arg(sheetPath)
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
    const int subtileHeight = tileHeight / MICRO_HEIGHT;

    std::unique_ptr<D1Pal> pal = loadPalette(opts);
    D1Gfx gfx;
    gfx.setPalette(pal.get());

    // frames, deduplicated by their content
    QHash<QByteArray, quint16> frameLookup;
    int microCount = 0;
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
        microCount++;

        D1GfxFrame frame;
        D1ImageFrame::load(frame, micro, pal.get());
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
    // properties of subtiles which were split off of an existing one
    QMap<int, int> splitSubtiles;
    D1Sol sol;
    if (!solPath.isEmpty() && !sol.load(solPath)) {
        fail("Failed to load " + solPath);
    }
    if (keepNumbering) {
        // keep every subtile of the original tileset, including the unused ones
        int subtileCount = sol.getSubtileCount();
        for (int t = 0; t < tileCount; t++) {
            for (quint16 index : refTil.getSubtileIndices(t)) {
                subtileCount = std::max(subtileCount, index + 1);
            }
        }
        subtiles.resize(subtileCount);
    }

    QList<QList<quint16>> tiles;
    for (int t = 0; t < tileCount; t++) {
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
            if (keepNumbering) {
                index = refTil.getSubtileIndices(t)[s];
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
                        splitSubtiles.insert(index, originalIndex);
                    }
                    warn(QString("Subtile %1 of tile %2 differs from the other uses of subtile %3, using subtile %4 instead.")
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
        tiles.append(tile);
    }

    if (gfx.getFrameCount() > MAX_TILESET_FRAMES) {
        fail(QString("The tileset needs %1 frames, but a tileset can hold at most %2.").arg(gfx.getFrameCount()).arg(MAX_TILESET_FRAMES));
    }

    // assemble the tileset
    OpenAsParam params;
    params.minWidth = SUBTILE_WIDTH;
    params.minHeight = subtileHeight;
    D1Sol emptySol;
    D1Min min;
    std::map<unsigned, D1CEL_FRAME_TYPE> celFrameTypes;
    min.load(QString(), &gfx, &emptySol, celFrameTypes, params);
    QList<quint16> emptySubtile;
    for (int i = 0; i < SUBTILE_WIDTH * subtileHeight; i++) {
        emptySubtile.append(0);
    }
    int unusedSubtiles = 0;
    for (size_t i = 0; i < subtiles.size(); i++) {
        if (!subtiles[i]) {
            unusedSubtiles++;
        }
        min.insertSubtile(static_cast<int>(i), subtiles[i] ? *subtiles[i] : emptySubtile);
    }
    if (unusedSubtiles != 0) {
        warn(QString("%1 subtile(s) of the original tileset are not used by any tile, they are left empty.").arg(unusedSubtiles));
    }

    D1Til til;
    til.load(QString(), &min);
    for (int t = 0; t < tiles.count(); t++) {
        til.insertTile(t, tiles[t]);
    }

    const int subtileCount = static_cast<int>(subtiles.size());
    if (sol.getSubtileCount() > subtileCount) {
        warn(QString("%1 has more entries than the tileset has subtiles, the extra ones are dropped.").arg(solPath));
    }
    while (sol.getSubtileCount() > subtileCount) {
        sol.removeSubtile(sol.getSubtileCount() - 1);
    }
    while (sol.getSubtileCount() < subtileCount) {
        sol.createSubtile();
    }
    for (auto it = splitSubtiles.cbegin(); it != splitSubtiles.cend(); ++it) {
        sol.setSubtileProperties(it.key(), sol.getSubtileProperties(it.value()));
    }

    D1Amp amp;
    OpenAsParam ampParams;
    ampParams.ampFilePath = ampPath; // report a missing file only if one was given
    if (!amp.load(ampPath, tileCount, ampParams)) {
        fail("Failed to load " + ampPath);
    }

    // save
    QString basePath = opts.output;
    basePath.chop(3);
    for (const char *extension : { "cel", "min", "til", "sol", "amp" }) {
        ensureWritable(basePath + extension);
    }
    if (!D1CelTileset::save(gfx, opts.output) || !min.save(opts.output) || !til.save(opts.output) || !sol.save(opts.output) || !amp.save(opts.output)) {
        fail("Failed to write the tileset to " + opts.output);
    }

    info(QString("Wrote %1 with .min/.til/.sol/.amp: %2 tile(s), %3 subtile(s), %4 frame(s) (%5 before deduplication).")
             .arg(opts.output)
             .arg(tileCount)
             .arg(subtileCount)
             .arg(gfx.getFrameCount())
             .arg(microCount));
    if (!solPath.isEmpty()) {
        info("Subtile properties from " + solPath);
    }
    if (!ampPath.isEmpty()) {
        info("Tile properties from " + ampPath);
    }
}

int intOption(const QCommandLineParser &parser, const QCommandLineOption &option, int minimum, int maximum)
{
    if (!parser.isSet(option)) {
        return 0;
    }
    bool ok;
    const int value = parser.value(option).toInt(&ok);
    if (!ok || value < minimum || value > maximum) {
        fail(QString("--%1 expects a number between %2 and %3.").arg(option.names().last()).arg(minimum).arg(maximum));
    }
    return value;
}

#ifdef Q_OS_WIN
// The application is built as a GUI application, so attach to the console it was started from to be able to print
void attachConsole()
{
    if (AttachConsole(ATTACH_PARENT_PROCESS)) {
        freopen("CONOUT$", "w", stdout);
        freopen("CONOUT$", "w", stderr);
    }
}
#endif

bool isHelpRequest(const char *arg)
{
    return qstrcmp(arg, "--help") == 0 || qstrcmp(arg, "-h") == 0 || qstrcmp(arg, "-?") == 0;
}

int printApplicationHelp(const char *program)
{
    const QString name = QFileInfo(QString::fromLocal8Bit(program)).fileName();
    print(stdout, QString("Usage: %1 [command [options]]\n"
                          "\n"
                          "Diablo 1 Graphics Tool, without a command the graphical editor is started.\n"
                          "\n"
                          "Commands:\n"
                          "  %2  Convert between Diablo graphics and standard image formats.\n"
                          "\n"
                          "Options:\n"
                          "  -h, --help  Displays this help.\n"
                          "\n"
                          "Run '%1 %2 --help' for the options of a command.")
                      .arg(name, COMMAND));
    return 0;
}

} // namespace

bool isCliInvocation(int argc, char *argv[])
{
    return argc > 1 && (qstrcmp(argv[1], COMMAND) == 0 || isHelpRequest(argv[1]));
}

int run(int argc, char *argv[])
{
#ifdef Q_OS_WIN
    attachConsole();
#endif
    if (isHelpRequest(argv[1])) {
        return printApplicationHelp(argv[0]);
    }

    QCoreApplication app(argc, argv);
    qInstallMessageHandler(messageHandler);

    QCommandLineParser parser;
    parser.setApplicationDescription(
        "Convert between Diablo graphics and standard image formats.\n"
        "\n"
        "  Images to sprite:  convert [-g N] <images or folder>... <out.cel|.cl2|.clx>\n"
        "  Sheet to sprite:   convert -f N [-g N] <sheet.png> <out.cel|.cl2|.clx>\n"
        "  Sprite to images:  convert <in.cel|.cl2|.clx> <folder | sheet.png | animation.gif>\n"
        "  Sprite to sprite:  convert [-g N] <in.cl2> <out.clx>\n"
        "  Sheet to tileset:  convert (-t N | --til in.til) <sheet.png> <out.cel>\n"
        "  Tileset to sheet:  convert [--isometric] [--specials s.cel] <level.cel> <sheet.png>  (with .min/.til/.sol next to it)\n"
        "  Monster tileset:   convert --monsters <diabdat folder | DIABDAT.MPQ> <monsters.png>\n"
        "  Object tileset:    convert --objects <diabdat folder | DIABDAT.MPQ> <objects.png>\n"
        "  All graphics:      convert --all <diabdat folder | MPQ> <output folder>\n"
        "\n"
        "Folders are read in natural order (frame2 before frame10), every image of an animated file is a frame.\n"
        "Sheets have one row per group, so a sprite written as a sheet converts back with --frames and --groups.\n"
        "Tileset sheets hold flat tiles (four subtiles side by side) like the 'Tiles' export of the GUI. Frames are\n"
        "deduplicated, and with --tiles the subtiles too. --til keeps the subtile numbering of an existing tileset.\n"
        "--isometric writes the tiles as they look in game instead (like the '2.5D MegaTile' export of the GUI), for use in\n"
        "map editors like Tiled, and --specials draws the special frames of the level over them (arches, tree tops).\n"
        "Which subtiles get which special frames is known for the tilesets of the game (listed in the game data),\n"
        "for other tilesets --specials-map takes a text file with one '<subtile> <frame>' entry per line (numbered from 1,\n"
        "as in the GUI, # starts a comment). '<subtile> <frame> <dx> <dy>' draws the frame over the subtile at that\n"
        "offset in the dungeon instead, like the arches of the catacombs (+x is down-right, +y is down-left on screen).\n"
        "--monsters and --objects write the monster and object tilesets of the Tiled setup in diasurgical/modding-tools\n"
        "(a sheet and a .tsx), from the graphics of DIABDAT.MPQ or the folder it is extracted to. The tiles are in the order\n"
        "its DUN extension expects.\n"
        "--all writes every CEL, CL2, CLX and PCX file under the input folder (or in the input MPQ) as an image, in the same\n"
        "folder structure.\n"
        "Sprites become sheets (frames of different sizes a folder of frames) and tilesets flat tile sheets, each drawn\n"
        "with the palette the GUI selects for it. The palette and how to convert a file back are printed for every file.\n"
        "The tables about the game (the special frames, the monsters and objects of the Tiled tilesets) come from the\n"
        "game data: the built-in one of retail Diablo or Hellfire, or a JSON file of a mod, see --game-data.");
    const QCommandLineOption helpOption = parser.addHelpOption();
    const QCommandLineOption paletteOption({ "p", "palette" }, "Palette (.pal or JASC) for mapping between colors and palette indices (default: the built-in palette).", "file");
    const QCommandLineOption groupsOption({ "g", "groups" }, "Split the frames equally into <n> groups (directions).", "n");
    const QCommandLineOption framesOption({ "f", "frames" }, "Number of frames in the input sheet.", "n");
    const QCommandLineOption columnsOption("columns", "Frames per row of the input sheet (default: frames / groups, so one row per group), or tiles per row of the output sheet of a tileset (default: 4, 8 with --isometric, 12 with --monsters, 13 with --objects).", "n");
    const QCommandLineOption formatOption("format", "Sprite format to write: cel, cl2 or clx (default: from the output extension).", "type");
    const QCommandLineOption noCelHeaderOption("no-cel-header", "Write CEL frames without frame headers.");
    const QCommandLineOption imageFormatOption("image-format", "Image format when writing frames to a folder or with --all (default: png).", "ext");
    const QCommandLineOption frameDelayOption("frame-delay", QString("Frame delay of an animated GIF in milliseconds (default: %1).").arg(DEFAULT_FRAME_DELAY), "ms");
    const QCommandLineOption tilesOption({ "t", "tiles" }, "Number of tiles in the input sheet, builds a tileset with new subtile numbering.", "n");
    const QCommandLineOption tilOption("til", "TIL file of the tiles in the input sheet, keeps its subtile numbering.", "file");
    const QCommandLineOption solOption("sol", "SOL file with the subtile properties (default: the one next to --til).", "file");
    const QCommandLineOption ampOption("amp", "AMP file with the tile properties (default: the one next to --til).", "file");
    const QCommandLineOption subtileHeightOption("subtile-height", "Height of the subtiles in 32px frames (default: from the sheet height).", "n");
    const QCommandLineOption isometricOption("isometric", "Write the tiles of a tileset as they look in game (2.5D), such a sheet can not be converted back.");
    const QCommandLineOption specialsOption("specials", "Special CEL of the tileset (e.g. l1s.cel), its frames are drawn over the tiles like in game.", "file");
    const QCommandLineOption specialsMapOption("specials-map", "Text file listing which subtiles get which special frames (default: the one of the game data for the tileset).", "file");
    const QCommandLineOption monstersOption("monsters", "Write the monster tileset for Tiled from the monster graphics of the game.");
    const QCommandLineOption objectsOption("objects", "Write the object tileset for Tiled from the object graphics of the game.");
    const QCommandLineOption allOption("all", "Write every graphic under the input folder or in the input MPQ as images to the output folder.");
    const QCommandLineOption gameDataOption("game-data", QString("Game data with the tables of the game: diablo, hellfire or a JSON file (default: %1).").arg(GameData::DEFAULT), "name|file");
    const QCommandLineOption verboseOption({ "v", "verbose" }, "Show diagnostic messages.");
    const QList<QCommandLineOption> options = {
        paletteOption, groupsOption, framesOption, columnsOption, formatOption, noCelHeaderOption, imageFormatOption,
        frameDelayOption, tilesOption, tilOption, solOption, ampOption, subtileHeightOption, isometricOption, specialsOption,
        specialsMapOption, monstersOption, objectsOption, allOption, gameDataOption, verboseOption
    };
    parser.addOptions(options);
    parser.addPositionalArgument("input", "Image files, folders of images, a sprite or a tileset.", "<input>...");
    parser.addPositionalArgument("output", "The file or folder to write.", "<output>");

    // drop the command name, the parser expects the options right after the program
    QStringList arguments = app.arguments();
    arguments.removeAt(1);

    auto usageHint = [&]() {
        return QString("Run '%1 %2 --help' for usage.").arg(QFileInfo(arguments[0]).fileName(), COMMAND);
    };

    if (!parser.parse(arguments)) {
        print(stderr, parser.errorText());
        print(stderr, usageHint());
        return 2;
    }
    if (parser.isSet(helpOption) || parser.isSet("help-all")) {
        QString help = parser.helpText();
        const int optionsPos = help.indexOf("[options]");
        if (optionsPos >= 0) {
            help.insert(optionsPos, QString(COMMAND) + " ");
        }
        fputs(help.toLocal8Bit().constData(), stdout);
        return 0;
    }
    verboseOutput = parser.isSet(verboseOption);

    try {
        Options opts;
        QStringList positional = parser.positionalArguments();
        if (positional.count() < 2) {
            fail("Expected at least one input and an output.\n" + usageHint());
        }
        opts.output = positional.takeLast();
        opts.inputs = positional;
        for (const QCommandLineOption &option : options) {
            if (parser.isSet(option)) {
                opts.givenOptions.append(option.names().last());
            }
        }
        opts.palettePath = parser.value(paletteOption);
        opts.groups = intOption(parser, groupsOption, 1, 0xFFFF);
        opts.frames = intOption(parser, framesOption, 1, 0xFFFF);
        opts.columns = intOption(parser, columnsOption, 1, 0xFFFF);
        opts.format = parser.value(formatOption);
        opts.noCelHeader = parser.isSet(noCelHeaderOption);
        opts.imageFormat = parser.value(imageFormatOption);
        if (parser.isSet(frameDelayOption)) {
            opts.frameDelay = intOption(parser, frameDelayOption, 10, 655350);
        }
        opts.tiles = intOption(parser, tilesOption, 1, 0xFFFF);
        opts.tilPath = parser.value(tilOption);
        opts.solPath = parser.value(solOption);
        opts.ampPath = parser.value(ampOption);
        opts.subtileHeight = intOption(parser, subtileHeightOption, 1, 0xFF);
        opts.isometric = parser.isSet(isometricOption);
        opts.specialsPath = parser.value(specialsOption);
        opts.specialsMapPath = parser.value(specialsMapOption);
        opts.monsters = parser.isSet(monstersOption);
        opts.objects = parser.isSet(objectsOption);
        opts.all = parser.isSet(allOption);
        QString gameDataError;
        if (!opts.gameData.load(parser.value(gameDataOption), gameDataError)) {
            fail(gameDataError);
        }

        // an MPQ as input is extracted, the files the conversion needs only
        std::unique_ptr<MpqArchive> mpq;
        if (opts.monsters || opts.objects) {
            const QString folder = opts.monsters ? "monsters/" : "objects/";
            mpq = extractMpqInput(opts, [&folder](const QString &file) { return file.startsWith(folder, Qt::CaseInsensitive); });
        } else if (opts.all) {
            mpq = extractMpqInput(opts, [](const QString &file) {
                const QString suffix = QFileInfo(file).suffix().toLower();
                // the graphics, and the files of the tilesets next to their CEL
                return gfxTypeFromSuffix(suffix) != GfxType::None || suffix == "pcx" || suffix == "min" || suffix == "til" || suffix == "sol" || suffix == "amp";
            });
        }

        if (opts.monsters) {
            monstersToTileset(opts);
        } else if (opts.objects) {
            objectsToTileset(opts);
        } else if (opts.all) {
            allToImages(opts);
        } else if (opts.tiles != 0 || !opts.tilPath.isEmpty()) {
            sheetToTileset(opts);
        } else {
            const GfxType inputType = opts.inputs.count() == 1 ? gfxTypeFromSuffix(QFileInfo(opts.inputs[0]).suffix()) : GfxType::None;
            if (inputType == GfxType::None) {
                imagesToSprite(opts);
            } else if (isTilesetCel(opts.inputs[0])) {
                tilesetToSheet(opts);
            } else {
                convertSprite(opts, inputType);
            }
        }
        if (opts.mpqReadErrors != 0) {
            fail(QString("%1 file(s) could not be read from %2.").arg(opts.mpqReadErrors).arg(opts.mpqInput));
        }
    } catch (const CliError &e) {
        print(stderr, QString("Error: ") + e.what());
        return 1;
    }

    return 0;
}

} // namespace Cli
