# Updating a Tileset from a Sheet

To repaint a tileset of the game, or one of your own that DUN files already use, export it as a sheet of flat
megatiles, paint over the sheet and read it back with Update from Sheet. The megatiles and subtiles keep their
numbers, their flags and their automap, so the game and the DUN files still find everything where they expect it.
Read [How Tilesets Work](how-tilesets-work.md) first for what frames, subtiles and megatiles are.

## Exporting the sheet

Open the tileset (e.g. `levels/l1data/l1.cel`, see [Opening Files](../../getting-started/opening-files.md)) and
select the palette it is drawn with, e.g. `l1_1.pal`. Use File > Export with Format PNG, File(s) One, Type Flat
MegaTile and Placement Grouped, see [Exporting](../../getting-started/exporting.md#tilesets).

The sheet has the megatiles in the order of their numbers, 4 to a row, each with its four subtiles side by side
(top, right, left and bottom). For the cathedral that is 206 megatiles, 1024×8320 pixels.

## Editing the sheet

![Megatile 1 of the cathedral before and after brightening its wall, subtile 3](../../assets/images/tilesets/sheet-edit.png)

Paint over the sheet in any paint program, and keep its layout:

- Keep the size of the sheet and the place of every megatile. The sheet must hold the same number of megatiles as the
    tileset, in the same order; to add megatiles, see [Adding megatiles](#adding-megatiles).
- Keep the floor and walls where they are, with the slanted edges where the game has them; the game draws the frames
    in fixed shapes (see [Frame encoding](tileset-properties.md#frame-encoding)).
- Keep the background transparent. Pixels less than half opaque are transparent.
- Paint with the colors of the palette, or close to them: each color is replaced by the nearest color of the palette
    selected in the tool, see [Choosing the colors](creating-a-tileset.md#choosing-the-colors).

### Subtiles that are used more than once

A subtile is usually used by several megatiles, so it is in the sheet several times. Paint it the same everywhere.
Above, the wall of megatile 1 is subtile 3, and the [Usage Report](editing-a-tileset.md#usage-report) shows that
megatiles 4, 6, 10 and 158 use it too, so the change was made in all five.

When a subtile looks different in one place than in another, the first megatile that uses it keeps the number, and
the others get a new subtile at the end, with the same flags, and the tool warns about each:

![The warnings of an update where subtile 3 was only changed in megatile 1](../../assets/images/tilesets/update-warning.png#only-light)
![The warnings of an update where subtile 3 was only changed in megatile 1](../../assets/images/tilesets/update-warning-dark.png#only-dark)

The tileset still looks as painted, but the game doesn't know the new subtiles, e.g. a door that the game opens by
swapping its subtile number. Unless you meant to split the subtile, paint it the same in every place, or change
another subtile that is only used where you want the change.

## Updating the tileset

With the tileset open and the palette selected, use Tileset > Update from Sheet and pick the sheet.

![The cathedral after the update, with the brighter wall in megatile 1](../../assets/images/tilesets/updated.png#only-light)
![The cathedral after the update, with the brighter wall in megatile 1](../../assets/images/tilesets/updated-dark.png#only-dark)

The tool replaces all frames with the ones of the sheet, stores identical frames only once, and picks the encoding of
each frame from its pixels. The subtiles and megatiles keep their numbers, the flags of the subtiles and the automap
of the megatiles stay as they were, and the status bar tells how many megatiles, subtiles and frames there are now.
A sheet that doesn't fit the tileset is refused, and the tileset stays as it was.

The update can't be undone. Save with File > Save, or close without saving to go back.

## On the command line

The [command line](../../reference/command-line.md) exports and updates the same way. Export the sheet, then convert
it back with `--til` and the TIL of the tileset:

```sh
# the cathedral to a sheet of flat megatiles
D1GraphicsTool convert -p levels/l1data/l1_1.pal levels/l1data/l1.cel l1.png
# the edited sheet back to a tileset, with the numbers and properties of the cathedral
D1GraphicsTool convert -p levels/l1data/l1_1.pal l1.png mymod/levels/l1data/l1.cel --til levels/l1data/l1.til
```

The second command writes the CEL, MIN, TIL, SOL and AMP into `mymod/levels/l1data/`, with the subtile flags and the
automap taken from the SOL and AMP next to the TIL. It prints the same warnings as the tool. Leave out `-p` to have
the tool make a palette from the sheet as well, see [Choosing the colors](creating-a-tileset.md#choosing-the-colors).

This makes it easy to keep the sheet as the source of a mod and rebuild the tileset whenever it changes.

## Adding megatiles

Update from Sheet keeps the megatiles the tileset has; it doesn't add any. To add megatiles, open the tileset and
right-click the view for MegaTile > Append with an image of the new flat megatiles (256 pixels wide, or a multiple for
several in a row), see [Editing a Tileset](editing-a-tileset.md#adding-frames-subtiles-and-megatiles). Save, export the
sheet again, and from then on the new megatiles are part of it.

New megatiles get new subtiles at the end without any flags or automap, so set them in the property tabs, see
[Tileset Properties](tileset-properties.md).
