# How Tilesets Work

The floors and walls of a level are built from a tileset: a set of small square frames, combined into subtiles,
combined into megatiles. Knowing how these fit together makes it easier to draw a tileset that the game can use.

## Frames, subtiles and megatiles

A tileset is a set of files with the same name, e.g. `l1.cel`, `l1.min`, `l1.til`, `l1.sol` and `l1.amp` for the
cathedral. See [File Formats](../../reference/file-formats.md#tilesets) for the details of each.

- **Frames** (the CEL) are the 32×32 pixel building blocks. Identical frames are stored only once, and frames
    without any pixels are not stored at all.
- **Subtiles** (the MIN) are columns of frames, 2 frames wide. The bottom of a subtile is a diamond of floor, and
    a wall stands on it, so a subtile is as tall as the tallest wall of the tileset: 8 frames (256 pixels) in town
    and hell, and 5 frames (160 pixels) in the other levels. A subtile is one square of the dungeon: monsters,
    items and objects stand on subtiles, and the properties of the SOL (solid, blocks light, ...) are per subtile.
- **Megatiles** (the TIL) are 2×2 subtiles. Level generation and DUN files place megatiles, and the properties of
    the AMP (the automap) are per megatile.

The main window calls subtiles *tiles* and megatiles *megatiles*, see
[The Main Window](../../getting-started/main-window.md#tilesets).

![Megatile 4 of the cathedral, flat, with its frames and subtiles outlined](../../assets/images/tilesets/megatile-frames.png)

Above is megatile 4 of the cathedral as a flat megatile: its four subtiles side by side (top, right, left and bottom),
divided by thick lines, and their frames outlined with thin lines. The empty frames are not stored. Below is the same
megatile as the game draws it, with the four subtiles placed in a diamond.

![The same megatile as it looks in the game](../../assets/images/tilesets/megatile-25d.png)

The game refers to megatiles and subtiles by number, in its code and in DUN files: level generation places walls,
doors and stairs by the numbers of their megatiles, and finds doors and stairs again by the numbers of their
subtiles. So the numbers of the megatiles and subtiles of the game's tilesets must stay the same when you change how
they look.

## Frame encoding

The game draws the frames of a tileset with a few fixed shapes: a square, a triangle on its left or right edge (the
edges of the floor diamond), or a trapezoid (a triangle with a square on top, where a wall meets the floor). Pixels
outside the shape are transparent, which is how the floor diamond and the walls get their slanted edges. The tool
picks the shape of each frame from its pixels when it imports a sheet; a frame that fits none of them is stored as a
square with transparent pixels. The Frame properties tab shows the shape of the current frame, see
[Frame encoding](tileset-properties.md#frame-encoding) for how the game uses each.

## Special frames

Some tilesets have a second CEL with special frames (`l1s.cel` for `l1.cel`), which the game draws over some
subtiles after the characters: the arches of doorways and the tree tops in town. See
[Exporting](../../getting-started/exporting.md#special-frames).

## Colors

Every graphic of the game is drawn with a palette of 256 colors, and each level type has its own palettes, e.g.
`l1_1.pal` to `l1_4.pal` for the cathedral (the game picks one of the four for each level) and `town.pal` for the
town. Each pixel of a frame is a number into the palette, so the same tileset looks different with another palette.

- The **lower 128 colors** belong to the level. The tileset is drawn with them.
- The **upper 128 colors** are shared by the items, the players, the monsters and the UI, and are the same in every
    palette. Leave them as they are, or those look wrong on your level.

The game lights a level by darkening its colors, and it does that by moving each pixel to a later color of the
palette, one color per light level, and to black once it runs past the end of a group of 16. So the level colors are
8 ramps of 16 colors, each going from a bright color to almost black, and color 0 is black. A tileset that uses colors
in the wrong order lights up in odd colors as the player walks around.

In the palettes of the game, the brightness of a ramp drops by the same amount with each color, so that every light
level darkens it by the same step, and the color after the last one would be black. The ramps start at about half
brightness, which keeps the levels darker than the items and monsters drawn on them. The first ramp has only 15 colors,
as color 0 is black. The town has no lighting, so its colors don't need ramps.

Some levels animate some of their first 32 colors by cycling them, such as the water and lava of the caves and hell,
and the Hellfire levels. Colors that cycle change all the time, so keep them out of anything that isn't meant to
move.
