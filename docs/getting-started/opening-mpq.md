# Opening an MPQ

The game keeps its files in MPQ archives: `DIABDAT.MPQ` for Diablo, and `hellfire.mpq` and the other `hf*.mpq` files for
Hellfire (`spawn.mpq` for the shareware version). The tool opens them directly, so you don't need an MPQ tool to look
at the game's graphics.

## Loading the MPQs

Use File > Manage MPQs to pick the MPQs the tool works with. Add MPQ... adds one or more MPQs, and Add Folder... adds a
folder, such as a mod or an MPQ that was extracted with an MPQ tool. You can also drop an MPQ on the main window, or
pick one from File > Open Recent.

The list is in the order the game reads the files: a file of an MPQ at the top is used instead of the file with the
same path in the MPQs below it, so a mod goes over `hellfire.mpq`, which goes over `DIABDAT.MPQ`. New MPQs are added
in that order: `DIABDAT.MPQ` at the bottom, `hellfire.mpq` above it, and mods at the top. Adding `DIABDAT.MPQ` or
`hellfire.mpq` also adds the other one if it is in the same folder, as Hellfire uses the files of both. Use Move Up and
Move Down to change the order, and Close MPQ to remove one from the list.

The MPQs stay loaded the next time you start the tool.

## Browsing the MPQs

Use File > Open from MPQ. A window opens with the graphics of all the loaded MPQs (their CEL, CL2, CLX and PCX files)
in their folders, each file once, as the game sees them:

![The Open from MPQ window, filtered with "fat"](../assets/images/getting-started/mpq-browser.png#only-light)
![The Open from MPQ window, filtered with "fat"](../assets/images/getting-started/mpq-browser-dark.png#only-dark)

Type part of a name in the Filter field to show only the files whose path contains it, e.g. `fat` for the
Overlord and the Butcher or `l1data` for the cathedral. To open a file, double-click it or select it and click
Open. The window stays open, so you can open one file after another.

## What gets opened with a file

A file opened from an MPQ opens like one from a folder, see [Opening Files](opening-files.md). The other files it needs
are taken from the loaded MPQs, in their order: the palettes and translations, and the MIN, TIL, SOL and AMP of a level
CEL, so it opens as a tileset. The palettes of Diablo are found for the files of `hellfire.mpq` too, e.g. the town
palette for the Hellfire town (`nlevels/towndata/town.cel`).

The loaded MPQs are also used for files you open from a folder: a graphic of a mod folder that has no palettes of its
own is shown with the palettes of the game.

To open a file with Open As, e.g. to give the width of its frames, open it from a folder that the MPQ is extracted to.

## Saving

MPQs are opened read-only. File > Save on a file from an MPQ asks where to save it, as Save As does. For a DevilutionX
mod, save it in the folder of the mod under the same path as in the MPQ (e.g. `monsters/fat/fatn.cl2`), so the game
loads it instead of the original. For a tileset, Save As also writes the MIN, TIL, SOL and AMP next to the CEL.
