# Creating a Tileset

Draw a PNG sheet of flat megatiles and import it to create a new tileset. The tool splits the artwork into [frames,
subtiles and megatiles](how-tilesets-work.md). To make the sheet from 3D models, see [Rendering a
Tileset](../3d-rendering/rendering-a-tileset.md).

If you're replacing an existing tileset, use [Update from Sheet](updating-from-a-sheet.md) after painting. A new
import assigns fresh subtile numbers and starts with empty flags and automap data.

## Using an existing tileset as a template

Use an existing tileset as a template to get the dimensions and positions of walls, doors and stairs right.
[Open](../../getting-started/opening-files.md) the cathedral tileset, `levels/l1data/l1.cel`, and choose [File >
Export](../../getting-started/exporting.md#tilesets). Set Format to PNG, File(s) to One, Type to Flat MegaTile and
Placement to Grouped. The cathedral sheet contains 206 megatiles, four per row.

## Drawing the sheet

![The first megatiles of a new tileset, made by recoloring the cathedral](../../assets/images/tilesets/sheet.png)

Place the top, right, left and bottom subtiles side by side in that order. Each is 64 pixels wide. This layout
exposes areas that would overlap in the game.

| Tileset | Megatile size | Rows of frames |
| --- | --- | --- |
| Town and Hell | 256×256 | 8 |
| Other levels | 256×160 | 5 |

Number the megatiles from left to right, then top to bottom. Choose any sheet width divisible by 256 pixels. You can
leave unused space at the end of the last row.

Preserve the [slanted edges](how-tilesets-work.md#frame-encoding) of floors and walls. Leave the background
transparent. Pixels below 50% opacity become transparent and all others become opaque.

Save the sheet as a PNG. The importer stores identical frames and subtiles only once.

## Choosing the colors

Use the lower 128 palette entries for the tileset. In lit levels, arrange the shades in
[ramps](how-tilesets-work.md#colors) so surfaces darken evenly.

### Using a level palette

For precise control over indices, load the level palette (such as `l1_1.pal`) in your paint program and save an
8-bit indexed sheet with that palette. If you prefer to paint in full color, choose the level palette on import. The
tool matches each pixel to the nearest available shade.

### Adjusting a palette

Choose Color > Export Palette as Image to get a 16×16 image. Place it beside a screenshot of the level and apply the
same color adjustments to both. Use adjustments that treat identical colors alike wherever they appear. Crop out the
16×16 palette and load it with [Color > Import Palette from
Image](../../getting-started/main-window.md#palette-translations-and-palette-hits).

### Generating a palette on the command line

Save a 24-bit or 32-bit sheet and convert it without specifying a palette. The tool groups colors by hue, starting
with the most common, and builds eight ramps of 16 evenly spaced shades. It keeps the upper 128 shared colors. Each
pixel takes the nearest available shade, so a few hues with many shades work best.

An 8-bit sheet already contains a palette. Without a palette argument the converter uses that palette as stored,
even if your paint program rearranged the shades.

For the caves, Hell and the Hellfire levels, use the level palette. A generated palette puts the most common hues in
the first rows, where [color cycling](../palettes/color-cycling.md) can make entire walls shimmer.

## Importing the sheet

Choose File > Import > Tileset Sheet.

![The Import dialog set up for a sheet of 206 megatiles](../../assets/images/tilesets/import-dialog.png#only-light)
![The Import dialog set up for a sheet of 206 megatiles](../../assets/images/tilesets/import-dialog-dark.png#only-dark)

1. Select the PNG under Input File.
2. Enter the number of megatiles in MegaTiles. Exclude empty spaces in the last row.
3. Set Tile height to 5 for 160 pixels or 8 for 256 pixels. Auto infers the value from the sheet height.
4. Select the level palette under Palette. Leave it empty only for a quick preview. The built-in palette lacks level
   colors and will use the shared colors.
5. Click Import. The status bar shows the megatile, subtile and frame counts.

![The new tileset in the main window, with its own palette](../../assets/images/tilesets/imported.png#only-light)
![The new tileset in the main window, with its own palette](../../assets/images/tilesets/imported-dark.png#only-dark)

On the [command line](../../reference/command-line.md), choose one of these commands depending on whether you need a
new palette.

```sh
# a new tileset and its palette, mylevel.pal, from a 24 or 32 bit sheet of 206 megatiles
D1GraphicsTool convert mylevel.png mylevel/mylevel.cel --tiles 206
# the same with the colors mapped to an existing palette
D1GraphicsTool convert -p l1_1.pal mylevel.png mylevel/mylevel.cel --tiles 206
```

Both commands write CEL, MIN, TIL, SOL and AMP files. The first also writes a PAL for a full-color sheet. To
continue editing, open the CEL and load the PAL with Color > Open Palette.

## Replacing an existing tileset

Open the original tileset, select the palette and choose Tileset > Update from Sheet. This preserves the numbers and
properties the game relies on.

On the command line, specify the original TIL with `--til`. The converter also reads the SOL and AMP beside it.

```sh
# the cathedral from a repainted sheet, with a palette made from it (mymod/levels/l1data/l1.pal)
D1GraphicsTool convert l1.png mymod/levels/l1data/l1.cel --til levels/l1data/l1.til
```

## Saving

For a new tileset, set the flags and automap symbols in the [Tile properties and MegaTile properties
tabs](tileset-properties.md). Until you do, players can walk through walls and the automap stays empty. Add [special
frames](special-frames.md) separately if the level needs them.

File > Save As writes the CEL and matching MIN, TIL, SOL and AMP files. Use Color > Save Palette As for the PAL.

In your [mod folder](../../getting-started/mod-setup.md), match the original paths. For the cathedral, save
`levels/l1data/l1.cel` and its companion files. The game picks a palette at random, so supply `l1_1.pal` through
`l1_4.pal` as four copies or four variants. Town uses just `levels/towndata/town.pal`.
