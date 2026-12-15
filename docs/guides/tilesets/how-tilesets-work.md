# How Tilesets Work

Diablo builds each level from megatiles. Each megatile contains four subtiles, and each subtile is a grid of 32×32
pixel frames. A single wall can appear in dozens of places while using just one set of frames.

## Frames, subtiles and megatiles

The cathedral tileset consists of five [files](../../reference/file-formats.md#tilesets) with the same base name.

| File | Contents |
| --- | --- |
| `l1.cel` | Frames. Identical frames share one entry and empty frames take no space. |
| `l1.min` | Subtiles. Each lists the frames in a column two frames wide. |
| `l1.sol` | Flags for each subtile, such as whether it blocks movement or light. |
| `l1.til` | Megatiles. Each lists four subtiles in a 2×2 arrangement. |
| `l1.amp` | The automap symbol for each megatile. |

A subtile covers one dungeon square, enough for a monster, item or object. The diamond at its base forms the floor.
The rest leaves room for the tallest wall in the tileset. Town and Hell use eight rows of frames (256 pixels). Other
levels use five (160 pixels). The [main window](../../getting-started/main-window.md#tilesets) calls a subtile a
*tile*.

![Megatile 4 of the cathedral, flat, with its frames and subtiles outlined](../../assets/images/tilesets/megatile-frames.png)

This flat view of cathedral megatile 4 shows the four subtiles side by side in storage order (top, right, left,
bottom). Thick lines separate subtiles and thin lines mark frames. In the game the same four subtiles form a
diamond.

![The same megatile as it looks in the game](../../assets/images/tilesets/megatile-25d.png)

Level generation and DUN files use megatile numbers to place walls, doors and stairs. The game then uses subtile
numbers to find doors and stairs during play. When repainting an existing tileset, [keep both sets of numbers
intact](editing-a-tileset.md#keep-the-numbers-in-place).

## Frame encoding

A floor diamond consists of a left and a right triangle. Where a wall meets the floor, a solid upper half turns each
triangle into a trapezoid. Pixels outside these shapes are transparent.

When importing a sheet, the tool checks each frame's pixels and chooses a shape. It uses a solid square for a full
frame and a transparent square for irregular outlines. The Frame properties tab shows the current
[encoding](tileset-properties.md#frame-encoding).

## Special frames

Doorway arches and treetops need to cover characters walking under them. The game draws these [special
frames](special-frames.md) from a second CEL after drawing the characters. For the cathedral, the file is `l1s.cel`.

## Colors

Each pixel stores an index into a [256-color palette](../palettes/the-palette.md). Town uses `town.pal`. The
cathedral uses one of four palettes, `l1_1.pal` through `l1_4.pal`, chosen at random for each level.

Use indices 0–127 for the level. Keep 128–255 unchanged so items, characters and the interface look the same
everywhere.

In a lit dungeon, each row of 16 level colors forms a ramp from bright to nearly black. Reserve index 0 for black,
leaving 15 shades in the first ramp. Each step into darkness moves a pixel one shade along its ramp. After the last
shade the pixel turns black.

The original ramps start at about half brightness so characters and items stand out. Space the shades evenly, with
black one step beyond the last shade. If the order is wrong, a wall can change hue or grow brighter as the player
walks away. Town has no lighting and needs no ramps.

In the caves, Hell and both Hellfire dungeons, some of the first 32 entries [cycle](../palettes/color-cycling.md).
Reserve those indices for animated details such as lava.
