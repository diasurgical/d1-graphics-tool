#include "cli.h"

#include <algorithm>
#include <cstdio>
#include <functional>
#include <memory>
#include <optional>

#include <QCollator>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QPainter>
#include <QTemporaryDir>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "convert/convert.h"
#include "convert/tiledtilesets.h"
#include "d1formats/d1amp.h"
#include "d1formats/d1cel.h"
#include "d1formats/d1celtileset.h"
#include "d1formats/d1cl2.h"
#include "d1formats/d1gfx.h"
#include "d1formats/d1gif.h"
#include "d1formats/d1min.h"
#include "d1formats/d1sol.h"
#include "d1formats/d1til.h"
#include "gamedata/gamedata.h"
#include "mpq/mpqarchive.h"
#include "mpq/mpqpacker.h"
#include "palette/d1pal.h"
#include "video/smackerconverter.h"

namespace Cli {

namespace {

using namespace Convert;

constexpr const char *COMMAND = "convert";
constexpr const char *PACK_COMMAND = "pack";
constexpr const char *VIDEO_COMMAND = "video";
constexpr int DEFAULT_FRAME_DELAY = 50;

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

// The messages of the shared conversions
class CliLog : public Log {
public:
    void info(const QString &text) override
    {
        Cli::info(text);
    }

    void warn(const QString &text) override
    {
        Cli::warn(text);
    }
};

CliLog cliLog;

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
    bool tiled = false;
    // the folder or MPQ of a mod, for --tiled
    QString modPath;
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
        images = splitSheet(sheets[0], opts.frames, opts.groups, opts.columns);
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

void spriteToSheet(Options &opts, D1Gfx &gfx)
{
    rejectOptions(opts, {}, "converting a sprite to a sheet");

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
    tileset.load(celPath, pal.get(), cliLog);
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
    SpecialFrames specialFrames;
    if (!opts.specialsMapPath.isEmpty() && opts.specialsPath.isEmpty()) {
        fail("--specials-map requires --specials, the special CEL with the frames to draw.");
    }
    if (!opts.specialsPath.isEmpty() && !specialFrames.load(opts.specialsPath, opts.specialsMapPath, celPath, opts.gameData, pal.get())) {
        fail("The game data (" + opts.gameData.name + ") has no special frames for " + QFileInfo(celPath).fileName() + ". Use --specials-map to tell which subtiles get which frames.");
    }
    auto tileOverlays = [&](int tileIndex) {
        if (opts.specialsPath.isEmpty()) {
            return TileOverlays();
        }
        return specialFrames.tileOverlays(til, tileIndex);
    };

    const int columns = opts.columns != 0 ? opts.columns : (opts.isometric ? ISOMETRIC_SHEET_TILES_PER_LINE : SHEET_TILES_PER_LINE);
    const QImage sheet = tilesetSheet(min, til, opts.isometric, columns, tileOverlays);
    const int tileWidth = sheet.width() / columns;
    const int tileHeight = sheet.height() / ((tileCount + columns - 1) / columns);

    if (specialFrames.missingFrames != 0) {
        warn(QString("%1 has only %2 frame(s), %3 special frame(s) are left out.").arg(opts.specialsPath).arg(specialFrames.frameCount()).arg(specialFrames.missingFrames));
    }
    if (specialFrames.droppedFrames != 0) {
        info(QString("%1 special frame(s) that fall on neighbouring tiles are left out.").arg(specialFrames.droppedFrames));
    }

    saveImage(sheet, outputPath, pal.get());
    info(QString("Wrote %1: %2 tile(s) of %3x%4px, subtiles are %5 frames high.").arg(outputPath).arg(tileCount).arg(tileWidth).arg(tileHeight).arg(min.getSubtileHeight()));
    if (reversible) {
        info(QString("Convert it back with --til %1 to keep the subtile numbering, or with --tiles %2 to renumber the subtiles.").arg(QDir::toNativeSeparators(tilPath)).arg(tileCount));
    } else if (!opts.isometric) {
        info("The special frames are part of the subtiles in the sheet, converting it back would add them to the tileset.");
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
    int extractedFiles;
    std::unique_ptr<MpqArchive> archive = extractMpq(opts.inputs[0], wanted, cliLog, &extractedFiles, &opts.mpqReadErrors);
    if (verboseOutput) {
        info(QString("Extracted %1 file(s) of %2 to %3.").arg(extractedFiles).arg(opts.inputs[0], QDir::toNativeSeparators(archive->extractFolder())));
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
    const QString folder = findGameFolder(opts.inputs[0], probe);
    if (folder.isEmpty()) {
        fail(QString("No %1 graphics found in %2, %3").arg(kind.left(kind.size() - 1), inputName(opts), usage));
    }
    return folder;
}

// The monster tileset of the Tiled setup in tiled/, from the monster graphics of the game
void monstersToTileset(Options &opts)
{
    rejectOptions(opts, { "monsters", "columns" }, "writing the monster tileset");
    const QString folder = gameFolder(opts, "monsters", monstersProbe(opts.gameData));

    std::unique_ptr<D1Pal> pal = loadPalette(opts);
    const TiledTilesetResult result = writeMonsterTileset(folder, folderName(opts, folder), opts.output, opts.gameData, pal.get(), opts.columns, cliLog);
    info(QString("Wrote %1: %2 monster(s) in %3x%3 tiles, and the Tiled tileset %4.").arg(opts.output).arg(result.drawn).arg(TiledTilesets::MONSTER_CELL_SIZE).arg(result.tsxPath));
}

// The object tileset of the Tiled setup in tiled/, from the object graphics of the game
void objectsToTileset(Options &opts)
{
    rejectOptions(opts, { "objects", "columns" }, "writing the object tileset");
    const QString folder = gameFolder(opts, "objects", objectsProbe(opts.gameData));

    std::unique_ptr<D1Pal> pal = loadPalette(opts);
    const TiledTilesetResult result = writeObjectTileset(folder, folderName(opts, folder), opts.output, opts.gameData, pal.get(), opts.columns, cliLog);
    info(QString("Wrote %1: %2 object(s) in %3x%3 tiles, and the Tiled tileset %4.").arg(opts.output).arg(result.drawn).arg(TiledTilesets::OBJECT_CELL_SIZE).arg(result.tsxPath));
}

// The tilesets of the Tiled setup in tiled/, from DIABDAT.MPQ and HELLFIRE.MPQ or the folders they are extracted to
void tiledKit(Options &opts)
{
    rejectOptions(opts, { "tiled", "mod" }, "writing the tilesets of the Tiled setup");
    if (opts.inputs.count() > 2) {
        fail("--tiled takes DIABDAT.MPQ and optionally HELLFIRE.MPQ (or the folders they are extracted to) as input.");
    }
    if (QFileInfo(opts.output).exists() && !QFileInfo(opts.output).isDir()) {
        fail("The output of --tiled must be a folder (the Tiled setup or its tilesets folder), " + opts.output + " is a file.");
    }

    const TiledKitParts parts;
    if (!opts.modPath.isEmpty()) {
        // the files of the game and the mod are merged, as the game sees them
        if (!QFileInfo::exists(opts.modPath)) {
            fail("Mod not found: " + opts.modPath);
        }
        QStringList sources = opts.inputs;
        sources.append(opts.modPath);
        int readErrors;
        std::unique_ptr<QTemporaryDir> merged = mergeSources(
            sources, [&parts](const QString &file) { return isTiledKitFile(file, false, parts) || isTiledKitFile(file, true, parts); }, cliLog, &readErrors);
        if (verboseOutput) {
            info(QString("Merged the files of %1 to %2.").arg(sources.join(", "), QDir::toNativeSeparators(merged->path())));
        }
        const QString hellfireFolder = opts.inputs.count() == 2 ? merged->path() : QString();
        const QString name = QString("%1 with %2").arg(opts.inputs[0], opts.modPath);
        const QString hellfireName = opts.inputs.count() == 2 ? QString("%1 with %2").arg(opts.inputs[1], opts.modPath) : QString();
        writeTiledKit(merged->path(), name, hellfireFolder, hellfireName, opts.output, parts, opts.gameData, cliLog);
        if (readErrors != 0) {
            fail(QString("%1 file(s) could not be read from %2.").arg(readErrors).arg(sources.join(", ")));
        }
        return;
    }

    // the MPQs are extracted to temporary folders, the files the tilesets need only
    std::unique_ptr<MpqArchive> archives[2];
    QString folders[2];
    for (int i = 0; i < opts.inputs.count(); i++) {
        const QString &input = opts.inputs[i];
        folders[i] = input;
        if (!QFileInfo(input).isFile()) {
            if (!QFileInfo(input).isDir()) {
                fail("Input not found: " + input);
            }
            continue;
        }
        if (!MpqArchive::isMpqPath(input)) {
            fail(input + " is not an MPQ archive.");
        }
        const bool hellfire = i == 1;
        int extractedFiles;
        int readErrors;
        archives[i] = extractMpq(
            input, [&](const QString &file) { return isTiledKitFile(file, hellfire, parts); }, cliLog, &extractedFiles, &readErrors);
        folders[i] = archives[i]->extractFolder();
        opts.mpqReadErrors += readErrors;
    }

    writeTiledKit(folders[0], opts.inputs[0], folders[1], opts.inputs.value(1), opts.output, parts, opts.gameData, cliLog);
    if (opts.mpqReadErrors != 0) {
        fail(QString("%1 file(s) could not be read from %2.").arg(opts.mpqReadErrors).arg(opts.inputs.join(" and ")));
    }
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

    std::unique_ptr<D1Pal> givenPal;
    if (!opts.palettePath.isEmpty()) {
        givenPal = loadPalette(opts);
    }
    auto paletteName = [&](D1Pal *pal) {
        const QString path = pal->getFilePath();
        return path.startsWith(':') ? QString("the built-in palette") : QDir::toNativeSeparators(inputDir.relativeFilePath(path));
    };

    const ExportAllResult result = exportAll(opts.inputs[0], inputName(opts), opts.output, extension, givenPal.get(), opts.gameData, cliLog, [&](const ExportedFile &file) {
        const QString relativePath = QDir::toNativeSeparators(file.relativePath);
        if (file.kind == ExportedFile::Kind::Tileset) {
            const QString tilPath = inputDir.relativeFilePath(siblingPath(inputDir.filePath(file.relativePath), "til"));
            info(QString("%1: %2 tile(s) with %3, convert back with --til %4.").arg(relativePath).arg(file.count).arg(paletteName(file.palette), QDir::toNativeSeparators(tilPath)));
            return;
        }
        if (file.kind == ExportedFile::Kind::Sheet) {
            QString back = QString("--frames %1").arg(file.count);
            if (file.groups > 1) {
                back += QString(" --groups %1").arg(file.groups);
            }
            info(QString("%1: %2 frame(s) in %3 group(s) with %4, convert back with %5.").arg(relativePath).arg(file.count).arg(file.groups).arg(paletteName(file.palette), back));
            return;
        }
        // the folder converts back to equally sized groups only
        QString hint;
        if (file.groups > 1 && file.equalGroups) {
            hint = QString(" Convert it back with --groups %1.").arg(file.groups);
        }
        info(QString("%1: %2 frame(s) in %3 group(s) with %4, written to a folder. %5%6")
                 .arg(relativePath)
                 .arg(file.count)
                 .arg(file.groups)
                 .arg(paletteName(file.palette), file.problem, hint));
    });

    info(QString("Wrote %1 sheet(s) and %2 folder(s) of frames to %3.").arg(result.sheets).arg(result.folders).arg(opts.output));
    if (result.failed != 0) {
        fail(QString("%1 of %2 file(s) could not be exported.").arg(result.failed).arg(result.files));
    }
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

    // the tiles of the sheet
    const bool keepNumbering = !opts.tilPath.isEmpty();
    D1Til refTil;
    QList<QList<quint16>> refTiles;
    QString solPath = opts.solPath;
    QString ampPath = opts.ampPath;
    if (keepNumbering) {
        if (!refTil.load(opts.tilPath, nullptr)) {
            fail("Failed to load " + opts.tilPath);
        }
        for (int t = 0; t < refTil.getTileCount(); t++) {
            refTiles.append(refTil.getSubtileIndices(t));
        }
        if (solPath.isEmpty() && QFileInfo::exists(siblingPath(opts.tilPath, "sol"))) {
            solPath = siblingPath(opts.tilPath, "sol");
        }
        if (ampPath.isEmpty() && QFileInfo::exists(siblingPath(opts.tilPath, "amp"))) {
            ampPath = siblingPath(opts.tilPath, "amp");
        }
    } else if (!solPath.isEmpty()) {
        fail("--sol requires --til, the subtiles are renumbered otherwise.");
    }

    // without --palette the tileset gets one: that of an 8 bit sheet, or one made from the colors of other sheets
    QImage sheet = sheets[0];
    std::unique_ptr<D1Pal> pal;
    QString newPalettePath;
    QString newPaletteSource;
    if (!opts.palettePath.isEmpty()) {
        pal = loadPalette(opts);
    } else {
        pal = std::make_unique<D1Pal>();
        newPalettePath = siblingPath(opts.output, "pal");
        if (sheet.colorCount() != 0) {
            sheet = sheet.convertToFormat(QImage::Format_Indexed8);
            const QVector<QRgb> colorTable = sheet.colorTable();
            for (int i = 0; i < D1PAL_COLORS; i++) {
                pal->setColor(i, i < colorTable.count() ? QColor(colorTable[i] | 0xFF000000) : QColor(0, 0, 0));
            }
            newPaletteSource = "the palette of the sheet";
        } else {
            sheet = makeLevelPalette(sheet, *pal);
            newPaletteSource = "the colors of the sheet";
        }
    }
    D1Sol sol;
    if (!solPath.isEmpty() && !sol.load(solPath)) {
        fail("Failed to load " + solPath);
    }
    D1Gfx gfx;
    gfx.setPalette(pal.get());
    const SheetTileset sheetTileset = readTilesetSheet(sheet, sheetPath, opts.tiles, keepNumbering ? &refTiles : nullptr, sol.getSubtileCount(), SUBTILE_WIDTH, opts.subtileHeight, gfx, cliLog);
    const int tileCount = sheetTileset.tiles.count();

    // assemble the tileset
    OpenAsParam params;
    params.minWidth = SUBTILE_WIDTH;
    params.minHeight = sheetTileset.subtileHeight;
    D1Sol emptySol;
    D1Min min;
    std::map<unsigned, D1CEL_FRAME_TYPE> celFrameTypes;
    min.load(QString(), &gfx, &emptySol, celFrameTypes, params);
    D1Til til;
    til.load(QString(), &min);
    applyTileset(sheetTileset, min, til, sol, solPath, cliLog);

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
    if (!newPalettePath.isEmpty()) {
        ensureWritable(newPalettePath);
    }
    if (!D1CelTileset::save(gfx, opts.output) || !min.save(opts.output) || !til.save(opts.output) || !sol.save(opts.output) || !amp.save(opts.output)) {
        fail("Failed to write the tileset to " + opts.output);
    }
    if (!newPalettePath.isEmpty() && !pal->save(newPalettePath)) {
        fail("Failed to write the palette to " + newPalettePath);
    }

    info(QString("Wrote %1 with .min/.til/.sol/.amp: %2 tile(s), %3 subtile(s), %4 frame(s) (%5 before deduplication).")
             .arg(opts.output)
             .arg(tileCount)
             .arg(sheetTileset.subtiles.count())
             .arg(gfx.getFrameCount())
             .arg(sheetTileset.microCount));
    if (!newPalettePath.isEmpty()) {
        info(QString("Wrote the palette %1 from %2, use --palette to map the sheet to an existing one.").arg(newPalettePath, newPaletteSource));
    }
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
                          "  %3     Pack a mod folder into an MPQ.\n"
                          "  %4    Convert a video or a folder of frames to a Smacker video (.smk) for the game.\n"
                          "\n"
                          "Options:\n"
                          "  -h, --help  Displays this help.\n"
                          "\n"
                          "Run '%1 %2 --help' for the options of a command.")
                      .arg(name, COMMAND, PACK_COMMAND, VIDEO_COMMAND));
    return 0;
}

int runPack(const QCoreApplication &app)
{
    QCommandLineParser parser;
    parser.setApplicationDescription(
        "Pack a mod folder into an MPQ.\n"
        "\n"
        "A (listfile) in the folder selects the files to pack, otherwise every file under the folder is packed. The\n"
        "archive gets a (listfile) of the packed files. Files that can not be packed (names that are not ASCII, or only\n"
        "differ in case from another file) and the entries of the listfile that are not found are reported.");
    const QCommandLineOption helpOption = parser.addHelpOption();
    const QCommandLineOption compressionOption("compression",
        QString("%1: as small as DevilutionX can read (default), or %2: no compression, readable by any MPQ tool.").arg(MpqPacker::DEVILUTIONX, MpqPacker::COMPATIBLE), "profile");
    const QCommandLineOption verboseOption({ "v", "verbose" }, "List every packed file.");
    parser.addOption(compressionOption);
    parser.addOption(verboseOption);
    parser.addPositionalArgument("folder", "The folder of the mod.", "<folder>");
    parser.addPositionalArgument("output", "The MPQ to write (default: the folder name with .mpq, next to the folder).", "[<output.mpq>]");

    QStringList arguments = app.arguments();
    arguments.removeAt(1);
    const QString usageHint = QString("Run '%1 %2 --help' for usage.").arg(QFileInfo(arguments[0]).fileName(), PACK_COMMAND);
    if (!parser.parse(arguments)) {
        print(stderr, parser.errorText());
        print(stderr, usageHint);
        return 2;
    }
    if (parser.isSet(helpOption)) {
        QString help = parser.helpText();
        const int optionsPos = help.indexOf("[options]");
        if (optionsPos >= 0) {
            help.insert(optionsPos, QString(PACK_COMMAND) + " ");
        }
        fputs(help.toLocal8Bit().constData(), stdout);
        return 0;
    }
    const QStringList positional = parser.positionalArguments();
    if (positional.isEmpty() || positional.count() > 2) {
        print(stderr, "Expected a folder and optionally an output.\n" + usageHint);
        return 2;
    }
    const QString compression = parser.value(compressionOption);
    if (!compression.isEmpty() && compression.compare(MpqPacker::DEVILUTIONX, Qt::CaseInsensitive) != 0 && compression.compare(MpqPacker::COMPATIBLE, Qt::CaseInsensitive) != 0) {
        print(stderr, QString("Error: --compression expects %1 or %2.").arg(MpqPacker::DEVILUTIONX, MpqPacker::COMPATIBLE));
        return 2;
    }
    verboseOutput = parser.isSet(verboseOption);

    const QString folder = positional[0];
    const QString output = positional.count() > 1 ? positional[1] : MpqPacker::defaultOutput(folder);
    const MpqPacker::Progress progress = [](int done, int total, const QString &file) {
        (void)done;
        (void)total;
        if (verboseOutput && !file.isEmpty()) {
            info(QDir::toNativeSeparators(file));
        }
        return true;
    };
    MpqPacker::Report report;
    QString error;
    if (!MpqPacker::pack(folder, output, MpqPacker::profileFromName(compression), progress, report, error)) {
        print(stderr, "Error: " + error);
        return 1;
    }
    for (const QString &line : MpqPacker::details(report)) {
        warn(line);
    }
    info(MpqPacker::summary(output, report));
    return 0;
}

int runVideo(const QCoreApplication &app)
{
    QCommandLineParser parser;
    parser.setApplicationDescription(
        "Convert a video or a folder of frames to a Smacker video (.smk), the format of the game's cutscenes.\n"
        "\n"
        "A folder has one image per frame, read in natural order (frame2 before frame10). Videos, and sound that is not a\n"
        "WAV file, are read with FFmpeg, which has to be installed.");
    const QCommandLineOption helpOption = parser.addHelpOption();
    const QCommandLineOption soundOption("sound", "Sound file (default: the sound of the video, none for a folder).", "file");
    const QCommandLineOption noSoundOption("no-sound", "Leave out the sound of the video.");
    const QCommandLineOption fpsOption("fps", QString("Frames per second, a whole number (default: %1). For a folder, the frame rate it was rendered at.").arg(Smacker::DEFAULT_FPS), "n");
    const QCommandLineOption sizeOption("size", QString("Size of the video, multiples of 4 (default: the size of the input, scaled down to fit %1x%2). Other shapes get black borders.").arg(Smacker::DEFAULT_MAX_SIZE.width()).arg(Smacker::DEFAULT_MAX_SIZE.height()), "WxH");
    const QCommandLineOption qualityOption("quality", QString("1 for the smallest file to 100 for the best picture (default: %1).").arg(Smacker::DEFAULT_VIDEO_QUALITY), "n");
    const QCommandLineOption noDitherOption("no-dither", "Use the closest color of the palette, instead of patterns that look like the colors in between.");
    parser.addOptions({ soundOption, noSoundOption, fpsOption, sizeOption, qualityOption, noDitherOption });
    parser.addPositionalArgument("input", "A video, or a folder with an image per frame.", "<input>");
    parser.addPositionalArgument("output", "The Smacker video to write.", "<output.smk>");

    QStringList arguments = app.arguments();
    arguments.removeAt(1);
    const QString usageHint = QString("Run '%1 %2 --help' for usage.").arg(QFileInfo(arguments[0]).fileName(), VIDEO_COMMAND);
    if (!parser.parse(arguments)) {
        print(stderr, parser.errorText());
        print(stderr, usageHint);
        return 2;
    }
    if (parser.isSet(helpOption) || parser.isSet("help-all")) {
        QString help = parser.helpText();
        const int optionsPos = help.indexOf("[options]");
        if (optionsPos >= 0) {
            help.insert(optionsPos, QString(VIDEO_COMMAND) + " ");
        }
        fputs(help.toLocal8Bit().constData(), stdout);
        return 0;
    }
    const QStringList positional = parser.positionalArguments();
    if (positional.count() != 2) {
        print(stderr, "Expected an input and an output.\n" + usageHint);
        return 2;
    }

    try {
        Smacker::Options opts;
        opts.input = positional[0];
        opts.output = positional[1];
        if (QFileInfo(opts.output).suffix().compare("smk", Qt::CaseInsensitive) != 0) {
            fail("The output must be a .smk file.");
        }
        opts.soundPath = parser.value(soundOption);
        opts.noSound = parser.isSet(noSoundOption);
        if (opts.noSound && !opts.soundPath.isEmpty()) {
            fail("Use either --sound or --no-sound, not both.");
        }
        if (parser.isSet(fpsOption)) {
            opts.fps = intOption(parser, fpsOption, 1, Smacker::MAX_FPS);
        }
        if (parser.isSet(sizeOption)) {
            const QStringList size = parser.value(sizeOption).toLower().split('x');
            opts.size = QSize(size.value(0).toInt(), size.value(1).toInt());
            if (size.count() != 2 || opts.size.isEmpty() || opts.size.width() > 4096 || opts.size.height() > 4096) {
                fail("--size expects a width and a height, like 320x240.");
            }
        }
        if (parser.isSet(qualityOption)) {
            opts.quality = intOption(parser, qualityOption, 1, 100);
        }
        opts.dither = !parser.isSet(noDitherOption);

        const Smacker::Result result = Smacker::convert(opts, cliLog);
        info(QString("Wrote %1: %2x%3, %4 frame(s) at %5 per second, %6 palette(s), %7, %8 KB.")
                 .arg(opts.output)
                 .arg(result.size.width())
                 .arg(result.size.height())
                 .arg(result.frames)
                 .arg(opts.fps)
                 .arg(result.palettes)
                 .arg(result.channels == 0 ? "no sound" : QString("%1 sound at %2 Hz").arg(result.channels == 2 ? "stereo" : "mono").arg(result.sampleRate))
                 .arg((result.fileSize + 1023) / 1024));
    } catch (const Error &e) {
        print(stderr, QString("Error: ") + e.what());
        return 1;
    }
    return 0;
}

} // namespace

bool isCliInvocation(int argc, char *argv[])
{
    return argc > 1 && (qstrcmp(argv[1], COMMAND) == 0 || qstrcmp(argv[1], PACK_COMMAND) == 0 || qstrcmp(argv[1], VIDEO_COMMAND) == 0 || isHelpRequest(argv[1]));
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
    if (qstrcmp(argv[1], PACK_COMMAND) == 0) {
        return runPack(app);
    }
    if (qstrcmp(argv[1], VIDEO_COMMAND) == 0) {
        return runVideo(app);
    }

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
        "  Tiled tilesets:    convert --tiled [--mod <mod>] <DIABDAT.MPQ> [HELLFIRE.MPQ] <tiled folder>  (or the extracted folders)\n"
        "\n"
        "Folders are read in natural order (frame2 before frame10), every image of an animated file is a frame.\n"
        "Sheets have one row per group, so a sprite written as a sheet converts back with --frames and --groups.\n"
        "Tileset sheets hold flat tiles (four subtiles side by side) like the 'Tiles' export of the GUI. Frames are\n"
        "deduplicated, and with --tiles the subtiles too. --til keeps the subtile numbering of an existing tileset.\n"
        "Without --palette the tileset gets a palette next to it: that of an 8 bit sheet, or else one made from the\n"
        "colors of the sheet, its level colors in ramps of 16 shades the game can darken for lighting.\n"
        "--isometric writes the tiles as they look in game instead (like the '2.5D MegaTile' export of the GUI), for use in\n"
        "map editors like Tiled, and --specials draws the special frames of the level over them (arches, tree tops).\n"
        "Which subtiles get which special frames is known for the tilesets of the game (listed in the game data),\n"
        "for other tilesets --specials-map takes a text file with one '<subtile> <frame>' entry per line (numbered from 1,\n"
        "as in the GUI, # starts a comment). '<subtile> <frame> <dx> <dy>' draws the frame over the subtile at that\n"
        "offset in the dungeon instead, like the arches of the catacombs (+x is down-right, +y is down-left on screen).\n"
        "--tiled writes every tileset the Tiled level editing kit needs into its tilesets folder: the images of the level\n"
        "tilesets (the crypt and the hive need HELLFIRE.MPQ), and the monster and object tilesets. It also copies the DUN\n"
        "files of the game to the levels folder of the kit, keeping the ones that are already there. With --mod, the files of\n"
        "the mod (a folder or an MPQ) are used over the ones of the game, as the game does.\n"
        "--monsters and --objects write the monster and object tilesets of the kit on their own (a sheet and a .tsx), from\n"
        "the graphics of DIABDAT.MPQ or the folder it is extracted to. The tiles are in the order its DUN extension expects.\n"
        "--all writes every CEL, CL2, CLX and PCX file under the input folder (or in the input MPQ) as an image, in the same\n"
        "folder structure.\n"
        "Sprites become sheets (frames of different sizes a folder of frames) and tilesets flat tile sheets, each drawn\n"
        "with the palette the GUI selects for it. The palette and how to convert a file back are printed for every file.\n"
        "The tables about the game (the special frames, the monsters and objects of the Tiled tilesets) come from the\n"
        "game data: the built-in one of retail Diablo or Hellfire, or a JSON file of a mod, see --game-data.");
    const QCommandLineOption helpOption = parser.addHelpOption();
    const QCommandLineOption paletteOption({ "p", "palette" }, "Palette (.pal, JASC, PCX or a 16x16 image) for mapping between colors and palette indices (default: the built-in palette, a tileset made from a sheet gets one of its own).", "file");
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
    const QCommandLineOption tiledOption("tiled", "Write the tilesets of the Tiled level editing kit to its folder, from the graphics of the game.");
    const QCommandLineOption modOption("mod", "Folder or MPQ of a mod, whose files --tiled uses over the ones of the game.", "folder|mpq");
    const QCommandLineOption allOption("all", "Write every graphic under the input folder or in the input MPQ as images to the output folder.");
    const QCommandLineOption gameDataOption("game-data", QString("Game data with the tables of the game: diablo, hellfire or a JSON file (default: %1).").arg(GameData::DEFAULT), "name|file");
    const QCommandLineOption verboseOption({ "v", "verbose" }, "Show diagnostic messages.");
    const QList<QCommandLineOption> options = {
        paletteOption, groupsOption, framesOption, columnsOption, formatOption, noCelHeaderOption, imageFormatOption,
        frameDelayOption, tilesOption, tilOption, solOption, ampOption, subtileHeightOption, isometricOption, specialsOption,
        specialsMapOption, monstersOption, objectsOption, tiledOption, modOption, allOption, gameDataOption, verboseOption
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
        opts.tiled = parser.isSet(tiledOption);
        opts.modPath = parser.value(modOption);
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

        if (opts.tiled) {
            tiledKit(opts);
        } else if (opts.monsters) {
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
    } catch (const Error &e) {
        print(stderr, QString("Error: ") + e.what());
        return 1;
    }

    return 0;
}

} // namespace Cli
