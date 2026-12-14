# Editing a Tileset

Small changes to a tileset, such as a new frame, another subtile or a few extra megatiles, can be made right in the
main window, without a round trip through a sheet. Read [How Tilesets Work](how-tilesets-work.md) first for what
frames, subtiles and megatiles are, and [The Main Window](../../getting-started/main-window.md#tilesets) for how to
move around a tileset. As in the main window, this guide calls the subtiles *tiles* when it names a button or menu.

To repaint many megatiles, export a sheet and use [Updating a Tileset from a Sheet](updating-from-a-sheet.md)
instead.

## Keep the numbers in place

Everything in a tileset is found by its number: subtiles list their frames by number, and megatiles their subtiles.
The tool keeps those lists right when you add or delete something, but the game also uses the numbers of the
subtiles and megatiles of its tilesets directly:

- Level generation places walls, doors, stairs and set pieces by the numbers of their megatiles, and the DUN files of
    quests and set levels are maps of megatile numbers.
- The game swaps subtiles by number, e.g. a closed door subtile for an open one when a door opens, and finds the
    subtiles that get arches or tree tops from the special CEL by their numbers (see
    [Special frames](../../getting-started/exporting.md#special-frames)).
- The flags of the SOL and the automap of the AMP belong to the numbers too (see
    [Tileset Properties](tileset-properties.md)).

So in a tileset that replaces one of the game, change how a subtile or megatile looks, but don't change its number:
add new parts at the end with Append, and don't Insert or Delete subtiles or megatiles before the last one. Frame
numbers are only used by the subtiles, so frames can be inserted, deleted and sorted freely. For a tileset of your
own, with your own level generation or DUN files, number things as you like, as long as the DUN files and the code
agree with the tileset.

The tool numbers everything from 1. DevilutionX counts the subtiles and megatiles from 0 in its code, so subtile 43
of the tool is 42 there.

## The context menu

![The context menu of the view, with the Tile submenu open](../../assets/images/tilesets/context-menu.png#only-light)
![The context menu of the view, with the Tile submenu open](../../assets/images/tilesets/context-menu-dark.png#only-dark)

Right-click the view for the Frame, Tile and MegaTile submenus. Each works on the current frame, tile or megatile:

- **Create** (Tile and MegaTile): a new empty subtile, or a new megatile of four times subtile 1, at the end. The `+`
    buttons of the Tiles and MegaTiles rows do the same, and the buttons next to them add a copy of the current
    subtile or megatile at the end.
- **Insert**: new parts from image files, before the current one.
- **Append**: new parts from image files, at the end.
- **Replace**: new pixels for the current part, from an image file.
- **Delete**: removes the current part.

Dropping image files on the view inserts them too, as frames, subtiles or megatiles by their size.

## Replacing frames, subtiles and megatiles

Replace takes one image of the exact size of the part:

- **Frame**: 32×32 pixels. The frame keeps its number, so every subtile that uses it changes.
- **Tile**: a subtile, 64 pixels wide and as tall as the subtiles of the tileset (160 or 256 pixels). Its frames are
    added at the end, and the subtile keeps its number and flags. Every megatile that uses it changes.
- **MegaTile**: a flat megatile, as in the Flat MegaTile export: 256 pixels wide, the four subtiles side by side.
    The megatile gets four new subtiles at the end, without flags, and its automap is reset. The subtiles it used
    before stay as they are.

A frame is shared by every subtile that uses it, and a subtile by every megatile. Check with the
[Usage Report](#usage-report) before you replace one. To change one megatile of the game without touching the others,
replace its subtiles one at a time, and only those that no other megatile uses, so that they keep their numbers and
flags. Pixels less than half opaque are transparent, and the tool picks the
[frame encoding](tileset-properties.md#frame-encoding) of every new frame from its pixels.

Replacing a subtile or megatile leaves its old frames, and replacing a megatile its old subtiles, in the tileset even
when nothing uses them anymore. Remove them with Cleanup Frames and Cleanup Tiles, see [The Tileset menu](#the-tileset-menu).

## Adding frames, subtiles and megatiles

Insert and Append take one or more images and cut each into parts of the size they add:

- **Frame**: any multiple of 32×32 pixels, read left to right and top to bottom, one frame per 32×32 square.
- **Tile**: any multiple of the size of a subtile, one subtile per block.
- **MegaTile**: any multiple of the size of a flat megatile, one megatile per block, so a sheet of flat megatiles adds
    all of them.

Squares and blocks that are completely transparent are skipped. New subtiles get frames of their own and new
megatiles subtiles of their own, even when the same ones are already in the tileset. Use Deduplicate Frames
afterwards to share the frames that are the same.

New subtiles start without flags and new megatiles without an automap. Set them in the property tabs, see
[Tileset Properties](tileset-properties.md).

## Building subtiles from frames, and megatiles from subtiles

A subtile or megatile can also be put together from parts that are already in the tileset, which costs no new frames.

![A new subtile built from the floor frames 6 and 7, in Tile mode](../../assets/images/tilesets/tile-mode.png#only-light)
![A new subtile built from the floor frames 6 and 7, in Tile mode](../../assets/images/tilesets/tile-mode-dark.png#only-dark)

To build a subtile:

1. Go to the subtile to change, or click `+` in the Tiles row for a new empty one, or the button next to it for a copy
    of the current one.
2. Click a spot in the subtile, the middle image. "Tile mode" shows at the top right.
3. Go to the frame that belongs there with the buttons or the number of the Frames row. The frame goes into the spot.
4. Click the next spot and pick its frame, and so on.

Above, a new subtile (454) of the cathedral gets the two floor frames of subtile 2: frame 6 in the bottom left spot and
frame 7 in the bottom right one.

Megatiles work the same way: click `+` in the MegaTiles row (or the button next to it for a copy), click one of the
four subtiles of the megatile, the right image, and go to the subtile that belongs there with the Tiles row.
"MegaTile mode" shows while you do.

Clicking the frame, the left image, leaves the mode, so browsing doesn't change anything. These changes can't be
undone, but nothing is written until you save, so close the file without saving to start over.

## Deleting

- **Frame**: asks first when a subtile uses the frame, and leaves a hole in those subtiles. The frames after it move
    down by one.
- **Tile**: refused while a megatile uses the subtile. The subtiles after it move down by one, and the megatiles are
    updated to match.
- **MegaTile**: deleted right away. The megatiles after it move down by one, so every DUN file that uses them is off.

Deleting a subtile or megatile of the game renumbers everything after it, see [Keep the numbers in
place](#keep-the-numbers-in-place). Only frame changes can be undone (Edit > Undo).

## Usage Report

![The Usage Report for frame 11 and subtile 3 of the cathedral](../../assets/images/tilesets/usage-report.png#only-light)
![The Usage Report for frame 11 and subtile 3 of the cathedral](../../assets/images/tilesets/usage-report-dark.png#only-dark)

Tileset > Usage Report lists which subtiles use the current frame, and which megatiles use the current subtile. Above,
frame 11 is only used by subtile 3, so it can be replaced on its own, while subtile 3, the wall of megatile 1, is
also used by megatiles 4, 6, 10 and 158, which change with it.

## The Tileset menu

![The Tileset menu](../../assets/images/tilesets/tileset-menu.png#only-light)
![The Tileset menu](../../assets/images/tilesets/tileset-menu-dark.png#only-dark)

- **Update from Sheet**: replaces the graphics with a sheet of flat megatiles, see
    [Updating a Tileset from a Sheet](updating-from-a-sheet.md).
- **Usage Report**: see [above](#usage-report).
- **Optimize Frames**: picks the [frame encoding](tileset-properties.md#frame-encoding) of every frame again from its
    pixels, and lists the frames that changed.
- **Deduplicate Tiles**: merges subtiles that use the same frames into the first of them, and renumbers the subtiles
    after them. The merged subtiles may have had different flags, and the game may use their numbers, so only use
    it on a tileset of your own.
- **Deduplicate Frames**: merges identical frames into the first of them. Safe for any tileset.
- **Cleanup Tiles**: deletes the subtiles that no megatile uses, and renumbers the subtiles after them. The game can
    place a subtile by its number without it being in a megatile, so only use it on a tileset of your own.
- **Cleanup Frames**: deletes the frames that no subtile uses. Safe for any tileset.
- **Sort Tiles**: renumbers the subtiles in the order the megatiles use them, and drops the ones no megatile uses.
    This changes the numbers of the subtiles, so only use it on a tileset of your own.
- **Sort Frames**: renumbers the frames in the order the subtiles use them. Safe for any tileset.

Each tells what it changed. They can't be undone, so save before you use them, and close without saving to go back.

The frames are where the size of a tileset is, so after replacing or adding parts run Deduplicate Frames and then
Cleanup Frames before saving. Cleanup Tiles after Cleanup Frames would leave the frames of the deleted subtiles, so
run Cleanup Tiles first.

## Saving

File > Save writes the CEL, MIN, TIL, SOL and AMP of the tileset. See
[Creating a Tileset](creating-a-tileset.md#saving) for the names the game expects.
