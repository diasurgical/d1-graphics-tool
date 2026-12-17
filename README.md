# Diablo Modding Kit

**[Read the modding guides](https://diasurgical.github.io/d1-modding-kit/)** · **[Download the latest release](https://github.com/diasurgical/d1-modding-kit/releases/latest)**

Make mods for Diablo and Hellfire with [DevilutionX](https://github.com/diasurgical/DevilutionX).
The documentation is full of step-by-step guides, from setting up your first mod to building a dungeon,
bringing a monster to life and giving townspeople new things to say.

[![Discord](https://img.shields.io/discord/830522505605283862.svg?logo=discord&logoColor=white&logoWidth=20&labelColor=7289DA&label=Discord&color=17cf48)](https://discord.gg/devilutionx)
[![Downloads](https://img.shields.io/github/downloads/diasurgical/d1-modding-kit/total.svg)](https://github.com/diasurgical/d1-modding-kit/releases)
[![Downloads](https://img.shields.io/github/v/release/diasurgical/d1-modding-kit)](https://github.com/diasurgical/d1-modding-kit/releases)
[![Downloads](https://img.shields.io/github/downloads-pre/diasurgical/d1-modding-kit/latest/total)](https://github.com/diasurgical/d1-modding-kit/releases)

## Diablo 1 Graphics Tool

Diablo 1 Graphics Tool (D1GT) is the editor you'll use for most graphics and mapping projects.
It runs on Windows, Linux and macOS.

![Editing Diablo graphics in D1GT](resources/demo001.gif)

- Browse the game's MPQ archives alongside your mod and preview animated sprites in different palettes.
- Edit sprites, tilesets and color translations, and import or export image sheets.
- Export tilesets for Tiled and pack your mod into an MPQ for DevilutionX.
- Automate conversions and bulk exports with the [command line](docs/reference/command-line.md).

See [Installation](docs/getting-started/installation.md) and [The Main Window](docs/getting-started/main-window.md)
to get started.

## Mapping with Tiled

The [Tiled kit](tiled/) opens and saves Diablo's DUN maps. Export the tilesets from your copy of the game with
D1GT, then [build a map](docs/guides/levels/creating-a-map.md) with ready-made walls, doors and stairs.
Place monsters and objects and [try the map in game](docs/guides/levels/using-a-map.md).

## 3D modeling with Blender

The [Blender template and sample models](modeling/) give you a camera and lighting that match the game.
Use the included scripts to [render a monster in eight directions](docs/guides/3d-rendering/rendering-a-monster.md)
or [make a tileset](docs/guides/3d-rendering/rendering-a-tileset.md).

## Modding with data tables and Lua

[Change items](docs/guides/data/items.md), [write your first script](docs/guides/lua/first-steps.md) or
[create a town](docs/guides/lua/creating-a-town.md). To see how the pieces fit together, play
[The Crash-Test Cathedral](docs/guides/the-demo-mod.md) and explore its [source files](demo-mod/).
The demo and guides target DevilutionX 1.6, currently in development.

## Contributing

[Write a guide or contribute code](CONTRIBUTING.md) · [Build from source](docs/development/building.md) · [Changelog](CHANGELOG.md)

[![Windows-x64](https://github.com/diasurgical/d1-modding-kit/actions/workflows/windows.yml/badge.svg)](https://github.com/diasurgical/d1-modding-kit/actions/workflows/windows.yml)
[![Windows-x86](https://github.com/diasurgical/d1-modding-kit/actions/workflows/windows-32.yml/badge.svg)](https://github.com/diasurgical/d1-modding-kit/actions/workflows/windows-32.yml)
[![Linux](https://github.com/diasurgical/d1-modding-kit/actions/workflows/linux.yml/badge.svg)](https://github.com/diasurgical/d1-modding-kit/actions/workflows/linux.yml)
[![Linux](https://github.com/diasurgical/d1-modding-kit/actions/workflows/linux-qt5.yml/badge.svg)](https://github.com/diasurgical/d1-modding-kit/actions/workflows/linux-qt5.yml)
[![macOS](https://github.com/diasurgical/d1-modding-kit/actions/workflows/macos.yml/badge.svg)](https://github.com/diasurgical/d1-modding-kit/actions/workflows/macos.yml)
[![CodeFactor](https://www.codefactor.io/repository/github/diasurgical/d1-modding-kit/badge)](https://www.codefactor.io/repository/github/diasurgical/d1-modding-kit)

Thanks to everyone who writes guides, shares examples, develops the tools, tests changes and reports bugs.

## License

Diablo 1 Graphics Tool is released under the [Sustainable Use License](LICENSE.md).
