# Installation

Diablo 1 Graphics Tool (D1GT) lets you browse Diablo and Hellfire archives, edit sprites, palettes and tilesets,
and pack a mod for DevilutionX. You can also [convert files on the command line](../reference/command-line.md).

Download the latest build from the [releases page](https://github.com/diasurgical/d1-modding-kit/releases).

| Platform | Download | Notes |
|----------|----------|-------|
| Windows (64-bit) | `D1GraphicsTool-Windows-x64.msi` | Installer, adds a Start menu entry |
| Windows (64-bit) | `D1GraphicsTool-Windows-x64.zip` | Portable, extract and run `D1GraphicsTool.exe` |
| Windows (32-bit) | `D1GraphicsTool-Windows-x86.msi` / `.zip` | For older 32-bit Windows |
| Linux | `D1GraphicsTool-Linux-x64.AppImage` | Runs on most distributions, make it executable and run it |
| Debian / Ubuntu | `D1GraphicsTool-Linux-x64.deb` | Needs Ubuntu 22.04 or newer |
| macOS | `D1GraphicsTool-macOS.dmg` | Universal build for Apple Silicon and Intel, macOS 12 or newer |
| Tiled kit | `D1GraphicsTool-Tiled-Kit.zip` | For editing levels, see [Setting Up for Modding](mod-setup.md#setting-up-the-tiled-kit) |
| Demo mod | `crashtest.mpq` | A mod made with all the guides, see [The Demo Mod](../guides/the-demo-mod.md) |

To build the tool yourself, see [Building from Source](../development/building.md).

## Game files

D1GT does not come with any of the game's files. To work with the original graphics, open the game's MPQ archives
(`DIABDAT.MPQ`, `hellfire.mpq`, `spawn.mpq`, ...) with File > Manage MPQs and open their files with File > Open from
MPQ, or extract them with an MPQ tool and open the files from the extracted folder.

See [Opening an MPQ](opening-mpq.md) to find your first sprite and [The Main Window](main-window.md) to preview
its animations and colors.
