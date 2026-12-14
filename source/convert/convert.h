#pragma once

#include <functional>
#include <map>
#include <memory>
#include <stdexcept>

#include <QImage>
#include <QList>
#include <QMap>
#include <QSet>
#include <QSize>
#include <QString>
#include <QStringList>

#include "d1formats/d1gfx.h"
#include "d1formats/d1min.h"
#include "d1formats/d1sol.h"
#include "d1formats/d1specials.h"
#include "d1formats/d1til.h"
#include "gamedata/gamedata.h"

class D1Pal;
class MpqArchive;
class QTemporaryDir;

// Conversions between Diablo graphics and standard image formats, shared by the command line and the GUI
namespace Convert {

// width of a subtile in tileset-frames (every Diablo tileset uses 2)
constexpr int SUBTILE_WIDTH = 2;
// tiles per line of a tileset sheet (same as the grouped export of flat tiles in the GUI)
constexpr int SHEET_TILES_PER_LINE = 4;
// tiles per line of a sheet of 2.5D tiles (same as the grouped export of 2.5D tiles in the GUI)
constexpr int ISOMETRIC_SHEET_TILES_PER_LINE = 8;
// the MIN format stores the frame indices in 12 bits
constexpr int MAX_TILESET_FRAMES = 0x0FFF;

// A conversion that failed, the message is meant for the user
class Error : public std::runtime_error {
public:
    explicit Error(const QString &message)
        : std::runtime_error(message.toStdString())
    {
    }

    QString message() const
    {
        return QString::fromStdString(this->what());
    }
};

// A conversion that the user canceled
class Canceled : public Error {
public:
    Canceled()
        : Error("Canceled.")
    {
    }
};

[[noreturn]] void fail(const QString &message);

// Receives the messages and the progress of a conversion
class Log {
public:
    virtual ~Log() = default;

    virtual void info(const QString &text) = 0;
    virtual void warn(const QString &text) = 0;
    // The progress of a longer conversion, returns false to cancel it
    virtual bool progress(int done, int total)
    {
        (void)done;
        (void)total;
        return true;
    }
};

// A log that keeps the messages, e.g. to show them when the conversion is done
class CollectingLog : public Log {
public:
    void info(const QString &text) override
    {
        this->infos.append(text);
    }

    void warn(const QString &text) override
    {
        this->warnings.append(text);
    }

    QStringList infos;
    QStringList warnings;
};

enum class GfxType {
    None,
    Cel,
    Cl2,
    Clx,
};

GfxType gfxTypeFromSuffix(const QString &suffix);
bool isReadableImage(const QString &path);
bool isWritableImageSuffix(const QString &suffix);
// The file next to path with the same base name and the given extension
QString siblingPath(const QString &path, const QString &extension);

// The save functions of the format classes report errors with message boxes, which are not available on the command
// line. Check up front that the file can be written so they do not run into that path.
void ensureWritable(const QString &path);

// Every image of the file (the frames of an animated one)
QList<QImage> readImages(const QString &path);
// Save an image, the palette is used to keep the palette indices in a PCX
void saveImage(const QImage &image, const QString &path, D1Pal *pal);

// Split a sheet into equally sized frames, in columns per row (0: frames / groups, so one row per group)
QList<QImage> splitSheet(const QImage &sheet, int frames, int groups, int columns);

// Image of a frame, a null image for empty frames
// Indexed images keep the palette indices of the frame (used for PCX)
QImage frameImage(D1Gfx &gfx, int frameIndex, bool indexed = false);
// Number of frames per group, 0 if the groups have different sizes
int equalGroupSize(D1Gfx &gfx);
void loadSprite(D1Gfx &gfx, const QString &path, GfxType type);

// Write every frame of the sprite as an image to the folder, empty frames as 1x1 transparent images
// Returns the names of the files written and the (0-based) indices of the empty frames
QSet<QString> writeFrames(D1Gfx &gfx, const QString &folder, const QString &inputPath, const QString &extension, QList<int> *emptyFrames);
// Why the sprite can not be written as a sheet, empty if it can
// fitsFolder tells whether the frames could be written to a folder instead
QString sheetProblem(D1Gfx &gfx, bool *fitsFolder);
// The frames of the sprite in a sheet with one row per group, sheetProblem() must have returned no problem
// An indexed sheet keeps the palette indices of the frames (for a PCX)
QImage spriteSheet(D1Gfx &gfx, bool indexed);

// A level CEL with the .min/.til/.sol files next to it
struct Tileset {
    D1Gfx gfx;
    D1Sol sol;
    D1Min min;
    D1Til til;

    void load(const QString &celPath, D1Pal *pal, Log &log);
};

// Whether the file is a level CEL with the .min/.til/.sol files next to it
bool isTilesetCel(const QString &path);

// The tiles of the tileset in a sheet, flat (four subtiles side by side) or as they look in game (isometric)
// The same layouts as the grouped exports of flat and 2.5D tiles in the GUI
QImage tilesetSheet(D1Min &min, D1Til &til, bool isometric, int columns, const std::function<TileOverlays(int)> &tileOverlays);

// The frames of the special CEL of a tileset (e.g. l1s.cel), drawn over its tiles like in game (arches, tree tops)
class SpecialFrames {
public:
    // Load the special CEL, which subtiles get which frames is read from mapPath, or else taken from the game data for
    // the tileset at tilesetPath. Returns false if neither knows which subtiles get which frames.
    bool load(const QString &celPath, const QString &mapPath, const QString &tilesetPath, const GameData &gameData, D1Pal *pal);

    TileOverlays tileOverlays(D1Til &til, int tileIndex);
    int frameCount();

    // special frames that fall on neighbouring tiles, so they are left out
    int droppedFrames = 0;
    // special frames that the special CEL does not have
    int missingFrames = 0;

private:
    D1Gfx gfx;
    D1Specials specials;
};

// The default special CEL of a tileset, named like the tileset with an s (l1.cel: l1s.cel, town.cel: towns.cel)
QString defaultSpecialsPath(const QString &tilesetPath);

// The frames, subtiles and tiles of a sheet of flat tiles (four subtiles side by side)
struct SheetTileset {
    int subtileHeight = 0;
    // the frame references of the subtiles (from 1, 0 for an empty frame), an empty list for the subtiles of the
    // reference tiles that no tile uses
    QList<QList<quint16>> subtiles;
    QList<QList<quint16>> tiles;
    // subtiles that were split off of a subtile of the reference tiles, as they look different in different tiles,
    // and the subtile they were split off of
    QMap<int, int> splitSubtiles;
    int unusedSubtiles = 0;
    // frames with color, before deduplication
    int microCount = 0;
};

/**
 * Split a sheet of flat tiles into frames, subtiles and tiles. The frames are added to gfx (which should be empty),
 * deduplicated by their content.
 * With refTiles the subtile numbering of those tiles is kept (refSubtileCount is the number of subtiles of the
 * reference, at least), otherwise the sheet holds tileCount tiles and the subtiles are deduplicated and renumbered.
 * subtileHeight is in frames, 0 to take it from the sheet. sheetName names the sheet in messages.
 */
SheetTileset readTilesetSheet(const QImage &sheet, const QString &sheetName, int tileCount, const QList<QList<quint16>> *refTiles, int refSubtileCount, int subtileWidth, int subtileHeight, D1Gfx &gfx, Log &log);

// Fail if a tileset with subtiles of currentHeight (0 for a new one) can not take the subtile height of the sheet, the
// editor limits the height to D1Min::MAX_SUBTILE_HEIGHT
void checkTileHeight(const SheetTileset &tileset, int currentHeight);

// Replace the subtiles of min and the tiles of til with the ones of the sheet, the subtile properties of sol are kept
// (and extended to the new subtiles). The subtile height of min is changed to the one of the sheet (see
// checkTileHeight). solName names the SOL in messages.
void applyTileset(const SheetTileset &tileset, D1Min &min, D1Til &til, D1Sol &sol, const QString &solName, Log &log);

// Number of colors of a palette that belong to the level, the rest are shared by the items, monsters and UI
constexpr int LEVEL_PALETTE_COLORS = 128;
// Colors of a shading ramp in the level colors, the game darkens a color by stepping down its ramp
constexpr int LEVEL_PALETTE_RAMP = 16;

/**
 * Make the palette of a level from the colors of a sheet without a palette of its own (not 8 bit). The level colors
 * (the lower 128) become 8 ramps of 16 colors from bright to dark, made from the colors of the sheet, so the game can
 * light the level by stepping down the ramps. Color 0 stays black, the upper 128 are those of the built-in palette.
 * Returns the sheet mapped to the level colors, with the indices of pal, transparent pixels are index 255 with a
 * transparent color.
 */
QImage makeLevelPalette(const QImage &sheet, D1Pal &pal);

// Write a Tiled tileset (.tsx) for a sheet of equally sized tiles, the tiles are named after tileNames (unnamed if empty)
void writeTiledTileset(const QString &path, const QString &name, const QString &imagePath, const QSize &imageSize, int tileSize, int columns, const QStringList &tileNames);

// The folder of the extracted MPQ that holds the graphics of the game data: the input if it holds probe (a path
// relative to that folder), or else its parent, so both the folder of the extracted MPQ and e.g. its monsters folder
// are accepted. Empty if neither holds probe.
QString findGameFolder(const QString &input, const QString &probe);
// The graphic the game folder of the monster and the object tileset must hold, empty if the game data has no tiles
QString monstersProbe(const GameData &gameData);
QString objectsProbe(const GameData &gameData);

struct TiledTilesetResult {
    // the tiles with graphics
    int drawn = 0;
    QString tsxPath;
};

// The monster and object tilesets of the Tiled setup in tiled/, from the graphics of the game in
// folder (see findGameFolder), written to outputPath (an image) and a .tsx next to it. columns is 0 for the default.
// folderName names the folder in messages (e.g. the MPQ it is extracted from).
TiledTilesetResult writeMonsterTileset(const QString &folder, const QString &folderName, const QString &outputPath, const GameData &gameData, D1Pal *pal, int columns, Log &log);
TiledTilesetResult writeObjectTileset(const QString &folder, const QString &folderName, const QString &outputPath, const GameData &gameData, D1Pal *pal, int columns, Log &log);
// The image of a level tileset of the Tiled setup: the tiles of the level CEL as they look in game, with the frames of
// the special CEL drawn in (none if specialsPath is empty), in columns. Written to outputPath. Returns the number of
// tiles.
int writeLevelTileset(const QString &celPath, const QString &specialsPath, int columns, const QString &outputPath, D1Pal *pal, const GameData &gameData, Log &log);

struct TiledKitParts {
    // the images of the level tilesets
    bool levels = true;
    bool monsters = true;
    bool objects = true;
    // the DUN files of the game, copied to the levels folder of the setup (nlevels for the ones of HELLFIRE.MPQ)
    bool dunFiles = true;
};

// Whether writeTiledKit needs the file of DIABDAT.MPQ (hellfire false) or HELLFIRE.MPQ, to extract only those
bool isTiledKitFile(const QString &path, bool hellfire, const TiledKitParts &parts);

/**
 * Write the tilesets of the Tiled setup in tiled/ from the graphics of the game, to output: the folder of the setup
 * (they go to its tilesets folder) or the tilesets folder itself. The DUN files go to the levels and nlevels folders
 * of the setup, the ones that are already there are kept. folder is the extracted DIABDAT.MPQ, hellfireFolder
 * the extracted HELLFIRE.MPQ, empty to leave out the levels of Hellfire. The names name the folders in messages.
 */
void writeTiledKit(const QString &folder, const QString &folderName, const QString &hellfireFolder, const QString &hellfireName, const QString &output, const TiledKitParts &parts, const GameData &gameData, Log &log);

// The palette a file is shown with in the GUI: the one of the PCX itself, or else the first one the game data lists
// for the file, or else the first one in its folder, or else the built-in one. Loaded palettes are kept in the cache,
// failed ones as null.
D1Pal *paletteFor(const QString &path, const GameData &gameData, std::map<QString, std::unique_ptr<D1Pal>> &cache);

// A file written by exportAll
struct ExportedFile {
    enum class Kind {
        // a tileset as a sheet of flat tiles
        Tileset,
        // a sprite as a sheet with one row per group
        Sheet,
        // a sprite as a folder of frames
        Folder,
    };

    // the path of the graphic, relative to the input folder
    QString relativePath;
    Kind kind;
    // tiles of a tileset, frames of a sprite
    int count = 0;
    int groups = 0;
    // whether the groups of the sprite have the same number of frames
    bool equalGroups = true;
    // why a sprite is written to a folder
    QString problem;
    D1Pal *palette = nullptr;
};

struct ExportAllResult {
    int files = 0;
    int sheets = 0;
    int folders = 0;
    int failed = 0;
};

// Whether exportAll writes the file, or needs it next to the graphics (the tilesets)
bool isExportAllFile(const QString &path);

/**
 * Write every CEL, CL2, CLX and PCX file under inputFolder as an image to outputFolder, in the same folder structure.
 * Sprites become sheets (frames of different sizes a folder of frames) and tilesets flat tile sheets, each drawn with
 * pal, or with the palette the GUI selects for it if pal is null. Files that fail are reported to the log and skipped.
 * exported is called for every file written. inputName names the input folder in messages (e.g. the MPQ it is
 * extracted from).
 */
ExportAllResult exportAll(const QString &inputFolder, const QString &inputName, const QString &outputFolder, const QString &extension, D1Pal *pal, const GameData &gameData, Log &log, const std::function<void(const ExportedFile &)> &exported);

// Extract the files of an MPQ that wanted accepts, and its palettes and translations which are needed to draw the
// graphics, to a temporary folder that is removed with the returned archive. The files that can not be read are
// reported to the log and counted in readErrors.
std::unique_ptr<MpqArchive> extractMpq(const QString &mpqPath, const std::function<bool(const QString &)> &wanted, Log &log, int *extractedFiles, int *readErrors);

/**
 * Copy the files of the sources (MPQs or folders, lowest priority first) that wanted accepts, and their palettes and
 * translations, to one temporary folder, each over the ones of the sources before it, like the game reads a mod over
 * hellfire.mpq over DIABDAT.MPQ. The paths are in lower case, as the game looks them up case-insensitively. The folder
 * is removed with the returned object. The files that can not be read are reported to the log and counted in
 * readErrors.
 */
std::unique_ptr<QTemporaryDir> mergeSources(const QStringList &sources, const std::function<bool(const QString &)> &wanted, Log &log, int *readErrors);

} // namespace Convert
