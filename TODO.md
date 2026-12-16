## TODO

### Merge modding-tools into this repository

The Tiled level editing kit in [modding-tools](https://github.com/diasurgical/modding-tools) depends on this tool for
its tilesets, so the two should live and be released together. This repository keeps its history and gains the kit.

- Afterwards: move the open modding-tools issues over, archive modding-tools and point its README to the docs.

### Guides for a full mod

What the docs still lack to make a whole mod. Add each guide to the nav in `zensical.toml`. Keep every example asset and
its source files, they go into the [demo mod](#demo-mod).

#### Game data

Mostly text, no new art needed.

- Overview of the data tables: every file in `txtdata` and what its columns do, building on
  [What a Mod Can and Can't Change](docs/getting-started/what-a-mod-can-change.md). Make clear how it differs from the
  [Game Data](docs/reference/game-data.md) page, which is about the tool's own JSON.
- Monsters: stats, AI, resistances, dungeon levels, treasure, and unique monsters with their packs.
- Items: adding a new item with its own icon and drop animation from Lua, unique items, prefixes and suffixes.
- Classes and spells: starting stats and loadout, experience, adding a class, and the costs and requirements of spells.

#### Text and quests

- Speeches: changing and adding them in `textdat.tsv`, using them as gossip and for quests (`quest_dialog.tsv`), and
  replacing the voice lines. The example speech has no voice.
    - Blocked by a fix in DevilutionX: with `None` as the sound of a speech, `PlaySFX` and `GetSFXLength` read outside the
      sound table. They should return early, the text then scrolls at the speed for speeches without sound.
- Changing the existing quests in `questdat.tsv`, and a small task of your own in Lua with a dialog option, a kill count
  or item to bring, and a reward. It can't be in the quest log.
- Translations: short, how a mod brings its own texts in other languages. Refer to DevilutionX's translation guide for
  the rest.

#### Art

- A load screen for the sample tileset, rendered from `modeling/tileset.blend`. Build on
  [Creating a Load Screen](docs/guides/fonts/creating-a-load-screen.md) and only cover what is different.
- Main menu (maybe): background, title screen, logo and the wide screen versions.

### Smacker encoder

There are no good encoders for the `.smk` videos of the game. Make a small tool that turns a video or a folder of frames
plus sound into one, then write a guide for replacing the cutscenes.

### Demo mod

The last step, when the guides above are done: one small mod made of the example assets of all the guides. It shows the
new things instead of adding them to the old ones.

- Turn off most of the game's monsters (`availability` `Never`) and items (`dropRate` 0) in their tables, so the new ones
  are what you meet and what drops. Keep the rows, as the game finds most of them by position.
    - Leave at least one low-level item of each kind the shops and drops pick from. DevilutionX reads outside its list
      when nothing matches.
    - Quest monsters and the ones of level 16 appear anyway, so keep the mod to the first levels or replace their
      sprites.
- Pack it as an MPQ and offer it for download at the end of a guide that goes through the mod from start to finish,
  including versions, save games and sharing it.
- Offer the source files as well: the Blender files, sheets, mixed sounds, maps, data tables and scripts.
- Make sure it has no files from the original game, and list the source and license of everything that isn't our own.
