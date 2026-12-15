# Editing a Tileset

Use the [main window](../../getting-started/main-window.md#tilesets) to edit individual frames, subtiles and
megatiles. The menus call a [subtile](how-tilesets-work.md) a *Tile*. For changes across many megatiles, [edit a
sheet](updating-from-a-sheet.md).

## Keep the numbers in place

When replacing a game tileset, use Replace to repaint existing parts and Append to add new ones. Inserting or
deleting a subtile or megatile shifts every number after it.

The tool updates references inside the tileset, but the game and DUN files also use those numbers.

- Level generation and DUN files place walls, doors, stairs and set pieces by megatile number.
- The game opens doors by swapping subtile numbers. It also uses those numbers to place [arches and
  treetops](special-frames.md).
- [Subtile flags and automap symbols](tileset-properties.md) belong to numbered entries in the SOL and AMP files.

You can renumber frames because only subtiles refer to them. For custom tilesets, keep the numbering consistent with
your own level generator and DUN files.

The tool counts from 1. DevilutionX code counts subtiles and megatiles from 0, so subtile 43 in the tool is 42 in
the code.

## The context menu

![The context menu of the view, with the Tile submenu open](../../assets/images/tilesets/context-menu.png#only-light)
![The context menu of the view, with the Tile submenu open](../../assets/images/tilesets/context-menu-dark.png#only-dark)

Right-click the view and choose Frame, Tile or MegaTile. Each submenu acts on the current selection.

| Command | Result |
| --- | --- |
| Create | Adds an empty subtile or a megatile containing four copies of subtile 1 at the end. |
| Insert | Adds images before the selection. |
| Append | Adds images at the end. |
| Replace | Loads new artwork for the selection. |
| Delete | Removes the selection. |

In the Tiles and MegaTiles rows, `+` creates a new entry. The adjacent button copies the current entry to the end.
Dropping images onto the view inserts them as frames, subtiles or megatiles according to their dimensions.

## Replacing frames, subtiles and megatiles

Check the [Usage Report](#usage-report) first. Replacing a shared frame changes every subtile that uses it.
Replacing a shared subtile changes every megatile that uses it.

Replace accepts one image with the exact dimensions of the selected part.

| Selection | Image size in pixels | What changes |
| --- | --- | --- |
| Frame | 32×32 | The frame keeps its number and gets new pixels. |
| Tile | 64×160 or 64×256 | The subtile keeps its number and flags. The tool appends its new frames. |
| MegaTile | 256×160 or 256×256, four subtiles side by side | The tool appends four new subtiles without flags and
resets the megatile's automap. |

To change just one game megatile and preserve its properties, replace only the subtiles unique to it. The tool
treats pixels below 50% opacity as transparent and chooses the [frame
encoding](tileset-properties.md#frame-encoding) from the image.

Old frames and subtiles remain in the tileset. Review the [cleanup commands](#the-tileset-menu) before removing
them.

## Adding frames, subtiles and megatiles

Insert and Append accept multiple images. Each image can contain a grid of parts. Use multiples of the dimensions in
the table above. The tool reads the grid from left to right and top to bottom, skipping fully transparent blocks.

Each new subtile gets its own frames and each new megatile gets its own subtiles, even when identical parts already
exist. Run Deduplicate Frames to share identical frames. Set [subtile flags and automap
symbols](tileset-properties.md) for the new entries.

## Building subtiles from frames, and megatiles from subtiles

You can assemble new pieces from existing artwork. Save before starting because these edits have no undo.

![A new subtile built from the floor frames 6 and 7, in Tile mode](../../assets/images/tilesets/tile-mode.png#only-light)
![A new subtile built from the floor frames 6 and 7, in Tile mode](../../assets/images/tilesets/tile-mode-dark.png#only-dark)

The example uses the two floor frames from cathedral subtile 2 to build subtile 454.

1. Click `+` in the Tiles row to create an empty subtile. To edit an existing one, enter its number or use the copy
   button to work on a duplicate.
2. Click the bottom-left position in the middle image. "Tile mode" appears at the upper right.
3. Select frame 6 in the Frames row. The frame fills the selected position.
4. Click the bottom-right position and select frame 7.

To build a megatile, click `+` or the copy button in the MegaTiles row. Click one of the four positions in the right
image to enter "MegaTile mode". Use the Tiles row to assign a subtile to that position.

Click the left image to return to browsing. While an editing mode is active, browsing the source parts changes the
selected position. Close without saving to discard your edits.

## Deleting

Only frame deletions support Edit > Undo. Each deletion [renumbers later entries](#keep-the-numbers-in-place).

- Frame > Delete asks for confirmation if any subtile uses the frame. Deleting it leaves a gap in those subtiles.
- Tile > Delete works only when no megatile uses the subtile. The tool updates references in the remaining
  megatiles.
- MegaTile > Delete takes effect immediately. DUN files that refer to later megatiles will point to the wrong
  entries.

## Usage Report

![The Usage Report for frame 11 and subtile 3 of the cathedral](../../assets/images/tilesets/usage-report.png#only-light)
![The Usage Report for frame 11 and subtile 3 of the cathedral](../../assets/images/tilesets/usage-report-dark.png#only-dark)

Choose Tileset > Usage Report to see which subtiles use the current frame and which megatiles use the current
subtile. In the cathedral, only subtile 3 uses frame 11. That subtile forms a wall in megatiles 1, 4, 6, 10 and 158,
so replacing frame 11 changes the wall in all five.

## The Tileset menu

![The Tileset menu](../../assets/images/tilesets/tileset-menu.png#only-light)
![The Tileset menu](../../assets/images/tilesets/tileset-menu-dark.png#only-dark)

Save before running commands that modify the tileset. They report their changes, but you need to close without
saving to reverse them.

[Update from Sheet](updating-from-a-sheet.md) replaces the artwork from a flat megatile sheet. [Usage
Report](#usage-report) lists shared parts. Optimize Frames checks every frame's
[encoding](tileset-properties.md#frame-encoding) against its pixels and lists any changes.

| Command | Effect |
| --- | --- |
| Deduplicate Frames | Keeps the first copy of each identical frame. |
| Cleanup Frames | Removes frames that no subtile uses. |
| Sort Frames | Orders frames by their first use in subtiles. |
| Deduplicate Tiles | Merges subtiles that use the same frames, even if their flags differ. |
| Cleanup Tiles | Removes subtiles that no megatile uses. |
| Sort Tiles | Orders subtiles by first use in megatiles and removes unused subtiles. |

The three frame commands preserve subtile numbers. Reserve the three tile commands for custom tilesets where you
control the numbering. The game can use a subtile directly even if no megatile references it.

To reduce the file size after adding or replacing artwork, run Deduplicate Frames followed by Cleanup Frames. If
you're also running Cleanup Tiles, run it first so Cleanup Frames can remove any frames left behind.

## Saving

File > Save writes the CEL, MIN, TIL, SOL and AMP files. For mod paths and palette names, see [Saving a
tileset](creating-a-tileset.md#saving).
