# Game Data

!!! note "Not the tables of the game"
    This page is about a file that this tool reads. For the tables that DevilutionX reads, with the stats of monsters
    and items, see [Data Tables](data-tables.md).

The tables about the files of the game come from a JSON file: which palettes and translations a graphics file is opened with, the monsters (and unique monsters) and their translations for the "Variant" selector, the special frames of the tilesets, and the tiles of the Tiled tilesets. The ones of retail Diablo and Hellfire are built in (see [resources/gamedata](https://github.com/diasurgical/d1-modding-kit/tree/master/resources/gamedata)). A mod can use its own copy: pick it in the settings under "Game data", or pass `--game-data mod.json` on the command line.

All paths are relative to the folder of the extracted MPQ (or the root of the MPQ when it is opened directly) and matched case-insensitively. `files` are patterns matched against the end of a path: `*` matches anything but `/`, `**` also matches `/`, and `?` matches one character. So `levels/l1data/*` matches every file of that folder, and `l1.cel` matches any file with that name. The first entry that matches and whose files exist is used:

```json
{
  "name": "My mod",
  "palettes": [
    {"files": ["levels/l1data/*"], "palettes": ["levels/l1data/l1_1.pal", "levels/l1data/l1_2.pal"]},
    {"files": ["monsters/**"], "palettes": ["levels/l1data/l1_1.pal"], "translations": ["plrgfx/stone.trn"]}
  ],
  "monsters": [
    {"id": "MT_NZOMBIE", "name": "Zombie", "sprite": "monsters/zombie/zombie"},
    {"id": "MT_BZOMBIE", "name": "Ghoul", "sprite": "monsters/zombie/zombie", "trn": "monsters/zombie/bluered.trn"}
  ],
  "uniqueMonsters": [
    {"type": "MT_NZOMBIE", "name": "Rotfeast the Hungry", "trn": "monsters/monsters/eth.trn"}
  ],
  "specials": [
    {"files": ["l1.cel"], "frames": [[12, 1], [132, 2, 0, 1]]}
  ],
  "tiled": {
    "monsters": [{"name": "Zombie", "monster": "MT_NZOMBIE"}],
    "objects": [{"name": "Small Chest", "sprite": "objects/chest1.cel", "frame": 1}, null]
  }
}
```

The first palette is selected. `translations` are the ones the game applies when drawing the file, like the stone curse. The `sprite` of a monster leaves out the animation letter and `.cl2`. The `frames` of `specials` use the format of the [special frames map](command-line.md#special-frames). The Tiled tiles must be in the order the DUN extension expects, and `null` marks a tile it doesn't use. When a DevilutionX data folder is set under "Monster variants" in the settings, its `monstdat.tsv` and `unique_monstdat.tsv` are used instead of the monsters of the game data.
