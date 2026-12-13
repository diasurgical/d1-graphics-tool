#pragma once

// The tilesets of the Tiled setup in tiled/.
//
// The DUN extension uses the monster and object tilesets for the monsters and objects of a level. It maps the ids in
// the DUN files to tiles by their position in the tileset, the tiles are listed in that order in the game data
// (GameData::tiledMonsters and GameData::tiledObjects).
//
// The level tilesets (.tsx) are part of the setup, as they hold the terrains for the automapping, only their images
// are exported from the game.
namespace TiledTilesets {

// name of the tileset, the extension looks the tileset up by it
constexpr const char *MONSTERS_NAME = "monsters";
// size of the cells of the monster tileset, the sprites are drawn at the bottom center of a cell
constexpr int MONSTER_CELL_SIZE = 160;
constexpr int MONSTER_COLUMNS = 12;

constexpr const char *OBJECTS_NAME = "objects";
// size of the cells of the object tileset, the sprites are drawn at the bottom center of a cell
constexpr int OBJECT_CELL_SIZE = 128;
constexpr int OBJECT_COLUMNS = 13;

// The image of a level tileset: the tiles of the level as they look in game, with the special frames drawn in. The
// paths are relative to the folder of the extracted MPQ.
struct LevelTileset {
    // the level CEL (with the .min/.til/.sol next to it) in HELLFIRE.MPQ, which is used if given, null for none
    const char *hellfireCel;
    // the level CEL in DIABDAT.MPQ, null for none
    const char *diabloCel;
    // the special CEL drawn over the tiles, in either MPQ (Hellfire uses the one of Diablo for its town), null for none
    const char *specials;
    // the image the .tsx of the setup refers to
    const char *image;
    // the columns of the .tsx of the setup
    int columns;
};

// The tileset of the town is made for the town of Hellfire, which has more tiles
constexpr LevelTileset LEVELS[] = {
    { "nlevels/towndata/town.cel", "levels/towndata/town.cel", "levels/towndata/towns.cel", "town_til.png", 8 },
    { nullptr, "levels/l1data/l1.cel", "levels/l1data/l1s.cel", "l1_til.png", 16 },
    { nullptr, "levels/l2data/l2.cel", "levels/l2data/l2s.cel", "l2_til.png", 16 },
    { nullptr, "levels/l3data/l3.cel", nullptr, "l3_til.png", 16 },
    { nullptr, "levels/l4data/l4.cel", nullptr, "l4_til.png", 8 },
    { "nlevels/l5data/l5.cel", nullptr, "nlevels/l5data/l5s.cel", "l5_til.png", 8 },
    { "nlevels/l6data/l6.cel", nullptr, nullptr, "l6_til.png", 8 },
};

} // namespace TiledTilesets
