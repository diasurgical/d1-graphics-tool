# Diablo 1 Graphics Tool
[![Discord](https://img.shields.io/discord/830522505605283862.svg?logo=discord&logoColor=white&logoWidth=20&labelColor=7289DA&label=Discord&color=17cf48)](https://discord.gg/devilutionx)
[![Downloads](https://img.shields.io/github/downloads/diasurgical/d1-graphics-tool/total.svg)](https://github.com/diasurgical/d1-graphics-tool/releases)
[![Downloads](https://img.shields.io/github/v/release/diasurgical/d1-graphics-tool)](https://github.com/diasurgical/d1-graphics-tool/releases)
[![Downloads](https://img.shields.io/github/downloads-pre/diasurgical/d1-graphics-tool/latest/total)](https://github.com/diasurgical/d1-graphics-tool/releases)
[![Windows-x64](https://github.com/diasurgical/d1-graphics-tool/actions/workflows/windows.yml/badge.svg)](https://github.com/diasurgical/d1-graphics-tool/actions/workflows/windows.yml)
[![Windows-x86](https://github.com/diasurgical/d1-graphics-tool/actions/workflows/windows-32.yml/badge.svg)](https://github.com/diasurgical/d1-graphics-tool/actions/workflows/windows-32.yml)
[![Linux](https://github.com/diasurgical/d1-graphics-tool/actions/workflows/linux.yml/badge.svg)](https://github.com/diasurgical/d1-graphics-tool/actions/workflows/linux.yml)
[![Linux](https://github.com/diasurgical/d1-graphics-tool/actions/workflows/linux-qt5.yml/badge.svg)](https://github.com/diasurgical/d1-graphics-tool/actions/workflows/linux-qt5.yml)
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
- Command line conversion between sprites/tilesets and images.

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
```

For a full list of features and changes see our [changelog](CHANGELOG.md).

## Acknowledgements
I would like to thank anyone who contributed to the development, bug reporting or testing of this tool.

# Legal

Diablo 1 Graphics Tool is made publicly available and released under the Sustainable Use License (see [LICENSE](LICENSE.md))
