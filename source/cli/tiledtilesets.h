#pragma once

// The tilesets the DUN extension of the Tiled setup in diasurgical/modding-tools uses for the monsters and objects of a
// level. The extension maps the ids in the DUN files to tiles by their position in the tileset, the tiles are listed in
// that order in the game data (GameData::tiledMonsters and GameData::tiledObjects).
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

} // namespace TiledTilesets
