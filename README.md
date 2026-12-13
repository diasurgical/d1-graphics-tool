# Diablo 1 Graphics Tool
[![Discord](https://img.shields.io/discord/830522505605283862.svg?logo=discord&logoColor=white&logoWidth=20&labelColor=7289DA&label=Discord&color=17cf48)](https://discord.gg/devilutionx)
[![Downloads](https://img.shields.io/github/downloads/diasurgical/d1-graphics-tool/total.svg)](https://github.com/diasurgical/d1-graphics-tool/releases)
[![Downloads](https://img.shields.io/github/v/release/diasurgical/d1-graphics-tool)](https://github.com/diasurgical/d1-graphics-tool/releases)
[![Downloads](https://img.shields.io/github/downloads-pre/diasurgical/d1-graphics-tool/latest/total)](https://github.com/diasurgical/d1-graphics-tool/releases)
[![Windows-x64](https://github.com/diasurgical/d1-graphics-tool/actions/workflows/windows.yml/badge.svg)](https://github.com/diasurgical/d1-graphics-tool/actions/workflows/windows.yml)
[![Windows-x86](https://github.com/diasurgical/d1-graphics-tool/actions/workflows/windows-32.yml/badge.svg)](https://github.com/diasurgical/d1-graphics-tool/actions/workflows/windows-32.yml)
[![Linux](https://github.com/diasurgical/d1-graphics-tool/actions/workflows/linux.yml/badge.svg)](https://github.com/diasurgical/d1-graphics-tool/actions/workflows/linux.yml)
[![Linux](https://github.com/diasurgical/d1-graphics-tool/actions/workflows/linux-qt5.yml/badge.svg)](https://github.com/diasurgical/d1-graphics-tool/actions/workflows/linux-qt5.yml)
[![macOS](https://github.com/diasurgical/d1-graphics-tool/actions/workflows/macos.yml/badge.svg)](https://github.com/diasurgical/d1-graphics-tool/actions/workflows/macos.yml)
[![CodeFactor](https://www.codefactor.io/repository/github/diasurgical/d1-graphics-tool/badge)](https://www.codefactor.io/repository/github/diasurgical/d1-graphics-tool)

Diablo 1 Graphics Tool can display and edit Diablo 1 assets (CEL/CL2 graphics files and PAL/TRN/TIL/MIN/SOL/AMP metadata).

![Screenshot 1](/resources/demo001.gif)

This tool is cross-platform, it can be compiled on Windows, Linux, or macOS (using the Qt5/6 Framework).
Go to the [releases page](https://github.com/diasurgical/d1-graphics-tool/releases) to download the latest build.

## Features
- Regular, level and compiled CEL support with animation.
- Mono and multi-group CL2 support with animation.
- PAL/TRN support.
- Palette hits and color translation hits display.
- Importing from and exporting to (multiple) image files (PNG, PCX, GIF, BMP, JPG, etc...).
- Conversion between sprites/tilesets and image sheets (File > Import, Tileset > Update from Sheet), also on the command line.
- Exporting every graphic of the game, or the monster and object tilesets for Tiled, at once (Tools menu or command line).
- Browsing and opening the graphics of the game's MPQ archives (DIABDAT.MPQ, hellfire.mpq, spawn.mpq, ...), read-only.

## Guides

- [Restoring the original menu fonts in DevilutionX](docs/restoring-original-fonts.md)

## Building

The tool needs CMake, a C++20 compiler and Qt 5.15 or Qt 6 (only the Widgets module).
zlib and bzip2 are optional, they are only needed to read MPQs that were repacked with them (the ones of the game don't use them).
The MPQ library [mpqfs](https://github.com/diasurgical/mpqfs) is downloaded when configuring. To build offline, download its archive (the URL is in `CMakeLists.txt`), extract it and pass `-DFETCHCONTENT_SOURCE_DIR_MPQFS=<folder>`.

Install the dependencies:

```sh
# Debian / Ubuntu
sudo apt install cmake g++ qt6-base-dev
# Fedora
sudo dnf install cmake gcc-c++ qt6-qtbase-devel
# macOS (Homebrew)
brew install cmake qt
```

On Windows, install Qt with the [Qt online installer](https://www.qt.io/download-qt-installer) and use Visual Studio 2019 or newer with CMake.

Then build:

```sh
cmake -S. -Bbuild -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j
```

The executable is `build/D1GraphicsTool` (`build/D1GraphicsTool.app` on macOS, `build\Release\D1GraphicsTool.exe` on Windows).

## Command line

`D1GraphicsTool convert [options] <input>... <output>` converts without opening the GUI, run `D1GraphicsTool convert --help` for all options.

```sh
# folder of frames (natural order) to a CL2 with 8 directions
D1GraphicsTool convert -p town.pal frames/ monster.cl2 --groups 8
# sheet with one row per direction to a CLX
D1GraphicsTool convert -p town.pal sheet.png monster.clx --frames 64 --groups 8
# sprite to a folder of PNGs, a sheet (one row per group) or an animated GIF
D1GraphicsTool convert -p town.pal monster.cl2 frames/
D1GraphicsTool convert -p town.pal monster.cl2 sheet.png
# tileset to a sheet of flat tiles and back, keeping the subtile numbering of the original TIL
D1GraphicsTool convert -p town.pal town.cel tiles.png
D1GraphicsTool convert -p town.pal tiles.png new/town.cel --til town.til
# sheet of flat tiles to a new tileset with deduplicated frames and subtiles
D1GraphicsTool convert -p town.pal tiles.png new/town.cel --tiles 128
# tileset to a sheet of 2.5D tiles with the arches drawn in, e.g. for the Tiled tilesets of modding-tools
D1GraphicsTool convert -p l1.pal l1.cel l1_til.png --isometric --specials l1s.cel --columns 16
# the monster tileset of modding-tools' Tiled setup (monsters.png and monsters.tsx), from the extracted DIABDAT.MPQ
D1GraphicsTool convert -p l1.pal --monsters diabdat/ monsters.png
# the object tileset of modding-tools' Tiled setup (objects.png and objects.tsx), from the extracted DIABDAT.MPQ
D1GraphicsTool convert -p l1.pal --objects diabdat/ objects.png
# every graphic of the extracted DIABDAT.MPQ as images, each with the palette the game uses for it
D1GraphicsTool convert --all diabdat/ images/
# the same straight from the MPQ (also works for --monsters and --objects)
D1GraphicsTool convert --all DIABDAT.MPQ images/
```

### Special frames

The game draws some frames of a separate CEL (`l1s.cel`, `l2s.cel`, `l5s.cel`, `towndata/towns.cel`) over some subtiles: the arches of the doorways in the dungeons and the tree tops in town. `--specials` draws them into the exported tiles. Which subtiles get which frame is listed in the [game data](#game-data) for the tilesets of the game, picked by the name of the tileset (`town`, `l1`, `l2` or `l5`). For other tilesets, pass a map with `--specials-map`:

```sh
D1GraphicsTool convert -p mylevel.pal mylevel.cel tiles.png --isometric --specials mylevels.cel --specials-map mylevel_specials.txt
```

In the GUI, the "Special frames" option of the 2.5D MegaTile export does the same, and takes the map under "Special map".

The map has one entry per line, `<subtile> <frame>`, numbered from 1 as in the GUI. A `#` starts a comment. Add `<dx> <dy>` to draw the frame over the subtile at that offset instead. +x is down-right on screen and +y is down-left. The game uses offsets for the arches over the catacomb passages. The cathedral's map would start like this:

```
# subtile  frame
12  1   # frame 1 is drawn over every use of subtile 12
11  2
253 3
```

The catacombs' arches over passages use offsets:

```
132 2 0 1   # subtile 132 puts frame 2 on the subtile below-left of it
132 1 0 2   # and frame 1 on the one after that
```

Frames that would land on a neighbouring tile are left out, as a single tile can't show them.

## Game data

The tables about the files of the game come from a JSON file: which palettes and translations a graphics file is opened with, the monsters (and unique monsters) and their translations for the "Variant" selector, the special frames of the tilesets, and the tiles of the Tiled tilesets. The ones of retail Diablo and Hellfire are built in (see [resources/gamedata](resources/gamedata)). A mod can use its own copy: pick it in the settings under "Game data", or pass `--game-data mod.json` on the command line.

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

The first palette is selected. `translations` are the ones the game applies when drawing the file, like the stone curse. The `sprite` of a monster leaves out the animation letter and `.cl2`. The `frames` of `specials` use the format of the [special frames map](#special-frames). The Tiled tiles must be in the order the DUN extension expects, and `null` marks a tile it doesn't use. When a DevilutionX data folder is set under "Monster variants" in the settings, its `monstdat.tsv` and `unique_monstdat.tsv` are used instead of the monsters of the game data.

For a full list of features and changes see our [changelog](CHANGELOG.md).

## Acknowledgements
I would like to thank anyone who contributed to the development, bug reporting or testing of this tool.

# Legal

Diablo 1 Graphics Tool is made publicly available and released under the Sustainable Use License (see [LICENSE](LICENSE.md))
