# Updating a Tileset from a Sheet

Use Tileset > Update from Sheet to repaint a tileset that the game or a DUN file already uses. The update preserves
[megatile and subtile](how-tilesets-work.md) numbers, subtile flags and automap data. Check for shared subtiles
before painting, since inconsistent edits can split one subtile into several.

## Exporting the sheet

1. [Open the tileset](../../getting-started/opening-files.md) and select its palette. For the cathedral, use
   `levels/l1data/l1.cel` and `l1_1.pal`.
2. Choose [File > Export](../../getting-started/exporting.md#tilesets). Set Format to PNG, File(s) to One, Type to
   Flat MegaTile and Placement to Grouped.

The cathedral sheet measures 1024×8320 pixels and contains 206 megatiles in numerical order, four per row. Each
megatile shows its top, right, left and bottom subtiles side by side.

## Editing the sheet

![Megatile 1 of the cathedral before and after brightening its wall, subtile 3](../../assets/images/tilesets/sheet-edit.png)

Paint over the exported PNG without moving or resizing the megatiles. Preserve the [slanted
edges](tileset-properties.md#frame-encoding) of floors and walls. Leave the background transparent. Pixels below 50%
opacity become transparent.

Paint with shades close to your [chosen palette](creating-a-tileset.md#choosing-the-colors). The tool matches each
pixel to the nearest palette entry during the update.

### Subtiles that are used more than once

In the example, the wall in megatile 1 is subtile 3. The [Usage Report](editing-a-tileset.md#usage-report) shows
that megatiles 4, 6, 10 and 158 also use it. Brighten the wall in all five places to keep a single shared subtile.

If the copies differ, the first megatile keeps the original subtile number. The tool appends new subtiles for the
other versions, copies the flags and warns you about the split.

![The warnings of an update where subtile 3 was only changed in megatile 1](../../assets/images/tilesets/update-warning.png#only-light)
![The warnings of an update where subtile 3 was only changed in megatile 1](../../assets/images/tilesets/update-warning-dark.png#only-dark)

The artwork can look right even when the new numbers break an interaction. For example, the game opens a door by
swapping specific subtile numbers. If you didn't intend to split a subtile, make every copy identical or edit a
subtile unique to the area you want to change.

## Updating the tileset

Save any earlier edits first. You can't undo a sheet update.

With the original tileset open and the palette selected, choose Tileset > Update from Sheet and select the edited
PNG.

![The cathedral after the update, with the brighter wall in megatile 1](../../assets/images/tilesets/updated.png#only-light)
![The cathedral after the update, with the brighter wall in megatile 1](../../assets/images/tilesets/updated-dark.png#only-dark)

The tool rebuilds the frames, stores identical frames once and chooses each encoding from the pixels. Check the new
counts in the status bar and review any warnings. If the sheet doesn't fit, the tool leaves the tileset unchanged.

Choose File > Save to keep the update or close without saving to discard it.

## On the command line

Run the first [command](../../reference/command-line.md) to export the sheet. After painting, run the second with
`--til` pointing to the original TIL.

```sh
# the cathedral to a sheet of flat megatiles
D1GraphicsTool convert -p levels/l1data/l1_1.pal levels/l1data/l1.cel l1.png
# the edited sheet back to a tileset, with the numbers and properties of the cathedral
D1GraphicsTool convert -p levels/l1data/l1_1.pal l1.png mymod/levels/l1data/l1.cel --til levels/l1data/l1.til
```

The second command reads the SOL and AMP beside the TIL and writes the updated CEL, MIN, TIL, SOL and AMP to
`mymod/levels/l1data/`. It reports the same warnings as the graphical tool. Omit `-p` to [generate a palette from a
full-color sheet](creating-a-tileset.md#choosing-the-colors).

## Adding megatiles

Update from Sheet requires the same number of megatiles in the same order. To expand the sheet, first right-click
the tileset view and choose [MegaTile > Append](editing-a-tileset.md#adding-frames-subtiles-and-megatiles). Supply a
flat image 256 pixels wide for one megatile or a multiple of 256 for several in a row.

Set the [flags and automap](tileset-properties.md) for the new subtiles and megatiles. Save the tileset and export a
fresh sheet that includes the additions.
