## TODO

### Merge modding-tools into this repository

The Tiled level editing kit in [modding-tools](https://github.com/diasurgical/modding-tools) depends on this tool for
its tilesets, so the two should live and be released together. This repository keeps its history and gains the kit.

- Afterwards: move the open modding-tools issues over, archive modding-tools and point its README to the docs.

### Guides for a full mod

What the docs still lack to make a whole mod. Add each guide to the nav in `zensical.toml`. Keep every example asset and
its source files, they go into the [demo mod](#demo-mod).

#### Text and quests

- Speeches: changing and adding them in `textdat.tsv`, using them as gossip and for quests (`quest_dialog.tsv`), and
  replacing the voice lines. The example speech has no voice.
    - Blocked by a fix in DevilutionX: with `None` as the sound of a speech, `PlaySFX` and `GetSFXLength` read outside the
      sound table. They should return early, the text then scrolls at the speed for speeches without sound.

#### Maps

[Editing DUN Files](docs/guides/levels/editing-dun-files.md) covers opening a map of the game, a small change to it and
seeing it in the game. Continue it up to a new map in the game, with screenshots:

- Stamps: placing one, the ones with variations, making your own from a selection, and AutoMap for the shadows
  afterwards. They show the graphics of the mod after an export with it.
- A map from scratch. People always get lost on the settings of a new map, so describe this step by step for beginners:
    - Every field of the New Map dialog with a screenshot: which value to pick, why, and which ones don't matter. The map
      must be isometric, with a fixed size and tiles of 128 × 64. The size is in tiles, each 2 × 2 subtiles in the game.
      How large a map can be, and what to do when a setting was wrong.
    - Adding the tilesets to the new map, and which layers it needs.
    - The rooms from stamps, then rock, doors and stairs. Empty cells become floor.
- Monsters and objects. People always get lost here too, so describe it just as thoroughly, with a screenshot of each step:
    - Adding an object layer and selecting it, picking a tile in the monster or object tileset, and placing it with
      Insert Tile. Selecting, moving, copying and deleting what is placed.
    - Snap to Fine Grid with 2 divisions, and which subtile a monster or object ends up on: the one above the point it
      is placed at. One monster and one object fit on a subtile.
    - What goes wrong: the tile layer is selected, so the tools are grayed out or a monster is painted as a tile; no
      snapping; the tileset isn't in the map; something stands in a wall.
    - Only the monsters of the game can be placed. A mod changes their rows to get its own there.
- Rooms in the transparency layer. An advanced part, after the map works in the game:
    - Drawing the shape of each room as a rectangle or polygon in an object layer named "Transparency", snapped to the
      subtiles. The name of the shape is the number of the room, without one it is room 1. Where shapes overlap, the
      later one counts.
    - Transparency: the walls in front of the room the hero sees into fade. Without shapes nothing does. Walls take the
      number of the room behind them. Show the same spot with and without, and with a wall in the wrong room.
    - Monster AI: the game also uses the numbers to tell whether a monster is in the same room as its target. Monsters
      that circle around the hero only do so in the same room, and stop when the hero leaves it. With several targets, a
      monster prefers one in its own room. Check each kind of AI in the code and list the monsters it changes.
    - Choosing numbers: the effect of the same number for two rooms, different numbers within one room, doorways, and 0
      for everything outside a shape (no fading, but for the AI all of it is one room).
    - Checking it in the game with `dev.display.tileData("dTransVal")`, which shows the number of each subtile.
- Exporting: keep the map as TMX and use Export As with the type "Diablo map format". Only typing `.dun` saves a TMX with
  the wrong name.
- Getting it in the game: the path in the mod, trying it with `dev.level.warp.map`, and where a map can be used without
  the console: in place of a map of the game, which keeps its size and entrance, or as a
  [town](docs/guides/lua/creating-a-town.md#a-map-of-your-own). List the maps of the game and where they are used.

### Demo mod

The last step, when the guides above are done: one small mod made of the example assets of all the guides. It shows the
new things instead of adding them to the old ones.

- Put the parts together. The dummies and clubs take the place of the example monster and item of the guides, and the
  numbers of the items can't change after the first release.
- Give it at least one map of its own, see [Maps](#maps).
- Pack it as an MPQ and offer it for download at the end of a guide that goes through the mod from start to finish,
  including versions, save games and sharing it.
- Offer the source files as well: the Blender files, sheets, mixed sounds, maps, data tables and scripts.
- Make sure it has no files from the original game, and list the source and license of everything that isn't our own.
