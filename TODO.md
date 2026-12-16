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

[Editing DUN Files](docs/guides/levels/editing-dun-files.md), [Creating a Map](docs/guides/levels/creating-a-map.md),
[Stamps](docs/guides/levels/stamps.md), [Monsters and Objects](docs/guides/levels/monsters-and-objects.md) and
[Rooms](docs/guides/levels/rooms.md) cover changing a map of the game, drawing a new one and filling it. Continue with
that map up to seeing it in the game, with screenshots:

- Exporting: keep the map as TMX and use Export As with the type "Diablo map format". Only typing `.dun` saves a TMX with
  the wrong name.
- Getting it in the game: the path in the mod, trying it with `dev.level.warp.map`, and where a map can be used without
  the console: in place of a map of the game, which keeps its size and entrance, or as a
  [town](docs/guides/lua/creating-a-town.md#a-map-of-your-own). List the maps of the game and where they are used.
    - Only one `dev.level.warp.map` per game: the next one brings back the monsters and objects of the first, and stops
      with an error if their graphics aren't loaded.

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
