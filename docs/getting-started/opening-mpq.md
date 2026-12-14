# Opening an MPQ

The game keeps its files in MPQ archives: `DIABDAT.MPQ` for Diablo, and `hellfire.mpq` and the other `hf*.mpq` files for
Hellfire (`spawn.mpq` for the shareware version). The tool opens them directly, so you don't need an MPQ tool to look
at the game's graphics.

## Browsing an MPQ

Use File > Open MPQ and select the MPQ, or drop it on the main window. A window opens with the graphics of the MPQ
(its CEL, CL2, CLX and PCX files) in their folders:

![The DIABDAT.MPQ window, filtered with "fat"](../assets/images/getting-started/mpq-browser.png#only-light)
![The DIABDAT.MPQ window, filtered with "fat"](../assets/images/getting-started/mpq-browser-dark.png#only-dark)

Type part of a name in the Filter field to show only the files whose path contains it, e.g. `fat` for the
Overlord and the Butcher or `l1data` for the cathedral. To open a file, double-click it or select it and click
Open. The window stays open, so you can open one file after another.

The MPQ is added to File > Open Recent, so you can open it again from there. If you open another MPQ, the window shows
that one instead.

## What gets opened with a file

A file opened from an MPQ opens like one from a folder, see [Opening Files](opening-files.md). The tool takes the other
files it needs from the same MPQ: the PAL and TRN files, and the files of the same folder, so a level CEL opens as a
tileset with its MIN, TIL, SOL and AMP, and a menu font with its BIN.

To open a file with Open As, e.g. to give the width of its frames, open it from a folder that the MPQ is extracted to.

## Saving

MPQs are opened read-only. File > Save on a file from an MPQ asks where to save it, as Save As does. For a DevilutionX
mod, save it in the folder of the mod under the same path as in the MPQ (e.g. `monsters/fat/fatn.cl2`), so the game
loads it instead of the original. For a tileset, Save As also writes the MIN, TIL, SOL and AMP next to the CEL.

## Hellfire

Each MPQ is opened on its own, but Hellfire reuses many files of Diablo, among them the palettes of the town and of
the levels of Diablo. Opened from `hellfire.mpq`, files that are drawn with such a palette (e.g. the Hellfire town,
`nlevels/towndata/town.cel`) show with the built-in palette instead, which turns most of their colors magenta.

To see them with the right colors, either load the palette in the Palette panel (Color > Open Palette) from an
extracted copy of `DIABDAT.MPQ`, or extract `hellfire.mpq` into the same folder as `DIABDAT.MPQ` and open the files
from there, with the game data set to Hellfire (the default, see [Settings](main-window.md#settings)).

Tools > Export Tiled Tilesets doesn't have this problem: it finds `hellfire.mpq` next to `DIABDAT.MPQ` and uses both,
see [Setting Up for Modding](mod-setup.md#setting-up-the-tiled-kit).
