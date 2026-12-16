# File Formats

Diablo keeps its graphics as 8-bit images: every pixel is an index into a 256-color palette, so the same file can look
different depending on the palette it's drawn with. The graphics and the palette are separate files, and a level is
built from several more files that describe how its pieces fit together.

## Overview

| Format | Holds | Read by |
|--------|-------|---------|
| CEL | Frames of a graphic: items, objects, UI, load screens, and the frames of a level tileset | Diablo, Hellfire, DevilutionX |
| CL2 | Frames of an animated sprite, usually in groups per direction: monsters, players, missiles, towners | Diablo, Hellfire, DevilutionX |
| CLX | DevilutionX's own sprite format, a simpler variant of CL2 | DevilutionX |
| PCX | A single image with its own palette: menu art and the menu fonts | Diablo, Hellfire, DevilutionX |
| PAL | A palette of 256 colors | Diablo, Hellfire, DevilutionX |
| TRN | A translation: a table that swaps each of the 256 colors for another | Diablo, Hellfire, DevilutionX |
| SMK | A Smacker video, with sound: the intro and the other cutscenes | Diablo, Hellfire, DevilutionX |
| BIN | The glyph widths of a menu font | Diablo, Hellfire |
| MIN | The subtiles of a tileset, as columns of tileset frames | Diablo, Hellfire, DevilutionX |
| TIL | The tiles (megatiles) of a tileset, each made of 2×2 subtiles | Diablo, Hellfire, DevilutionX |
| SOL | The properties of each subtile, e.g. whether it blocks movement, light or missiles | Diablo, Hellfire, DevilutionX |
| AMP | The automap shape and flags of each tile | Diablo, Hellfire, DevilutionX |

The tool opens CEL, CL2, CLX and PCX files (File > Open), and the other files together with them. SMK files are only
written, from the [command line](command-line.md#videos). DUN files, which
lay out fixed levels from the tiles of a TIL, are edited with the Tiled kit, see
[Editing DUN Files](../guides/levels/editing-dun-files.md).

## Graphics

**CEL** files hold a list of frames, each compressed with run-length encoding where index 0 marks a transparent
pixel. The frames don't store their width, so the game knows it for each file. The tool guesses it, and Open As lets
you give it. Some CEL files hold several groups of frames, and frames may start with a clipping header that lets the
game skip to a given line. The frames of a level tileset are a special kind of CEL: they have no header, are all
32×32 pixels and use one of a few fixed encodings (square, triangles, trapezoids), which the MIN file selects.

**CL2** is the format of the animated sprites. It works like a CEL with a clipping header, but is compressed better.
A monster has a CL2 per animation (e.g. `zombien.cl2` for standing, `zombiew.cl2` for walking), and each holds one
group of frames per direction.

**CLX** is the format DevilutionX converts CEL and CL2 files into when it loads them. Unlike them, it stores the width of
each frame. DevilutionX reads some graphics only as CLX, such as its fonts (`fonts/NN-XX.clx`) and the graphics
it adds to the game.

**PCX** is a standard image format. The game uses it for the menu (`ui_art`), where each image has its own palette.
The menu fonts are PCX files (`fontNNg.pcx`, `fontNNs.pcx`) whose glyph widths are in a **BIN** file of the same size
number (`fontNN.bin`). The tool reads the BIN next to the PCX and opens the font as one frame per character.

## Colors

A **PAL** file holds the 256 RGB colors of a palette. Each level type has its own palettes (`l1_1.pal` to `l1_4.pal`,
...) and so does the town. The game also makes the light shading at runtime from the palette, so the colors of a
palette are arranged in ramps from light to dark.

A **TRN** file maps each of the 256 colors to another color of the palette. The game uses them for the color variants
of monsters (e.g. a Ghoul is a Zombie drawn through a TRN), for unique monsters, and for effects like the stone curse
(`plrgfx/stone.trn`) and the infravision of the players. In the tool, the Translation panel shows and edits it, and
Sprite > Apply Translation writes it into the frames.

## Tilesets

A level tileset is a set of files with the same name, e.g. `l1.cel`, `l1.min`, `l1.til`, `l1.sol` and `l1.amp` for
the cathedral:

- The **CEL** holds the frames, the 32×32 building blocks of the tileset.
- The **MIN** describes the subtiles. Each subtile is a column of frames, 2 frames wide and 5 or 8 frames tall depending
  on the tileset, and each entry also says how its frame is encoded. A subtile is the unit the game places monsters,
  items and objects on.
- The **TIL** describes the tiles (also called megatiles). Each tile is made of 2×2 subtiles. Level generation and DUN
  files work in tiles.
- The **SOL** has a byte per subtile with its flags: solid (blocks movement), block light, block missile, transparent
  (shown see-through when the player is behind it), allow trap, and left/right masked.
- The **AMP** has two bytes per tile: the shape it is drawn with on the automap, and its flags (doors, arches,
  grates, dirt and stairs).

The game uses tiles and subtiles by number, both in its code and in DUN files, so their numbers must not change when a
tileset is edited.

Some tilesets have a second CEL with special frames (`l1s.cel`, `l2s.cel`, `l5s.cel`, `towndata/towns.cel`), which the
game draws over some subtiles: the arches of the doorways in the dungeons and the tree tops in town. Which subtiles get
which frame is part of the [game data](game-data.md).
