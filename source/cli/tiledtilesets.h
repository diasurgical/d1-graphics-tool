#pragma once

#include <QList>

// The tilesets the DUN extension of the Tiled setup in diasurgical/modding-tools uses for the monsters and objects of a
// level. The extension maps the ids in the DUN files to tiles by their position in the tileset, so the order of the
// entries is fixed.
namespace TiledTilesets {

// name of the tileset, the extension looks the tileset up by it
constexpr const char *MONSTERS_NAME = "monsters";
// size of the cells of the monster tileset, the sprites are drawn at the bottom center of a cell
constexpr int MONSTER_CELL_SIZE = 160;
constexpr int MONSTER_COLUMNS = 12;

struct Monster {
    const char *name;
    // path of the graphics relative to the monsters folder, without the animation letter and extension
    const char *sprite;
    // TRN relative to the monsters folder, without the extension, nullptr for none
    const char *trn;
};

// The monster tiles, in the order of the tileset. The monster types of the game (monstdat.tsv) up to Malignus, except
// the worms, whose graphics are not part of the game.
const QList<Monster> &monsters();

constexpr const char *OBJECTS_NAME = "objects";
// size of the cells of the object tileset, the sprites are drawn at the bottom center of a cell
constexpr int OBJECT_CELL_SIZE = 128;
constexpr int OBJECT_COLUMNS = 13;

struct Object {
    // empty for the tiles the extension does not use
    const char *name;
    // CEL relative to the objects folder, without the extension, nullptr for a tile without graphics
    const char *sprite;
    // frame shown when the object is placed in the game, numbered from 1
    int frame;
};

// The object tiles, in the order of the tileset (objectIdToTileId of diablo-dun.js)
const QList<Object> &objects();

} // namespace TiledTilesets
