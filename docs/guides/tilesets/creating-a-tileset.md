# Creating a Tileset

You draw a tileset as a sheet of megatiles in any paint program, and the tool cuts it up into frames, subtiles and
megatiles. Read [How Tilesets Work](how-tilesets-work.md) first for what those are.

## Starting from a tileset of the game

The easiest start is a tileset of the game: export it as a sheet and paint over it. The megatiles stay in their
places, so the walls, doors and stairs are where the game expects them, and you see the size and shape of every part.

Open the tileset (e.g. `levels/l1data/l1.cel`, see [Opening Files](../../getting-started/opening-files.md)) and use
File > Export with Format PNG, File(s) One, Type Flat MegaTile and Placement Grouped. See
[Exporting](../../getting-started/exporting.md#tilesets). For the cathedral this gives a sheet of 206 megatiles, 4 to
a row.

## Drawing the sheet

![The first megatiles of a new tileset, made by recoloring the cathedral](../../assets/images/tilesets/sheet.png)

A sheet holds flat megatiles: the four subtiles of each megatile side by side (top, right, left and bottom), so every
pixel of every subtile can be drawn.

- Each megatile is 256 pixels wide (four subtiles of 64), and as tall as a subtile: 256 pixels for 8 frames as in
    town and hell, 160 for 5 frames as in the other levels. All megatiles of a tileset have the same height.
- The megatiles go from left to right and top to bottom, in the order of their numbers. A row can hold any number of
    megatiles, so the sheet is a multiple of 256 pixels wide. The last row may be partly empty.
- Leave everything that isn't floor or wall transparent. Pixels are either transparent or not: anything less than
    half opaque counts as transparent, anything else as a solid color.
- Keep the slanted edges of the floor and walls where the tilesets of the game have them; the game draws the frames in
    fixed shapes (see [Frame encoding](how-tilesets-work.md#frame-encoding)).

Save the sheet as PNG. Identical frames and subtiles are stored only once, so repeating a pattern costs nothing.

## Choosing the colors

The tileset is drawn with the lower 128 colors of the palette, in ramps of 16 from bright to dark so that the game
can light it (see [Colors](how-tilesets-work.md#colors)). There are three ways to get there:

- **Paint with a palette of the game.** Load the palette of the level (e.g. `l1_1.pal`) into the paint program and
    save the sheet as an 8 bit image with it. You choose every color, and they light up as in the game.
- **Use an existing palette.** Paint in any colors and select the palette when you import the sheet: each color is
    replaced by the nearest color of the palette. This is how you keep the palette of the level you replace.
- **Adjust an existing palette.** Color > Export Palette as Image writes the palette as a 16×16 image. Put it next to
    a screenshot of the level, adjust both with the color tools of the paint program, cut the 16×16 square back out
    and use Color > Import Palette from Image (see [The Main Window](../../getting-started/main-window.md#palette-translations-and-palette-hits)).
    As long as the tools change each color the same way wherever it is, the ramps stay ramps.
- **Let the tool make a palette.** Paint in any colors, save the sheet as a 24 or 32 bit image, and import it on the
    command line without a palette. The tool groups the colors of the sheet by hue into 8 ramps of 16 shades, the most
    used hues first, each from the brightest color of the hue down in even steps as in the palettes of the game, and
    keeps the upper 128 colors of the game. Each color is replaced by the nearest shade, so a
    sheet with many different hues loses some of them; paint with a few hues in many shades for the best result.

On the command line, an 8 bit sheet imported without a palette brings its own: the tool uses the palette saved in the
image as it is. Paint programs order the colors of an 8 bit image as they please, without ramps, so do this only with
a palette made for the game. Save the sheet in 24 or 32 bit to have the tool make a palette instead.

The caves, hell and the Hellfire levels animate some of the first 32 colors of their palette (see
[Colors](how-tilesets-work.md#colors)), and a made palette puts the most used hues there. For those levels, map the
sheet to their palette instead.

## Importing the sheet

File > Import > Tileset Sheet makes a new tileset from a sheet.

![The Import dialog set up for a sheet of 206 megatiles](../../assets/images/tilesets/import-dialog.png#only-light)
![The Import dialog set up for a sheet of 206 megatiles](../../assets/images/tilesets/import-dialog-dark.png#only-dark)

- **Input File**: the sheet.
- **MegaTiles**: the number of megatiles in the sheet.
- **Tile height**: the height of the subtiles in frames, 5 for 160 pixels and 8 for 256. Auto takes it from the
    height of the sheet.
- **Palette**: the palette the colors of the sheet are mapped to. Leave it empty only to have a quick look: the
    built-in palette has no level colors, so the tileset gets the colors of the items and monsters.

Click Import. The tileset opens with the palette selected, and the status bar tells how many megatiles, subtiles and
frames it got.

![The new tileset in the main window, with its own palette](../../assets/images/tilesets/imported.png#only-light)
![The new tileset in the main window, with its own palette](../../assets/images/tilesets/imported-dark.png#only-dark)

The [command line](../../reference/command-line.md) does the same, and makes a palette when you don't give one:

```sh
# a new tileset and its palette, mylevel.pal, from a 24 or 32 bit sheet of 206 megatiles
D1GraphicsTool convert mylevel.png mylevel/mylevel.cel --tiles 206
# the same with the colors mapped to an existing palette
D1GraphicsTool convert -p l1_1.pal mylevel.png mylevel/mylevel.cel --tiles 206
```

It writes the CEL, MIN, TIL, SOL and AMP, and the PAL when it makes one. To continue in the tool, open the CEL and
then the palette (Color > Open Palette).

## Replacing a tileset of the game

Importing a sheet as a new tileset numbers the subtiles anew, in the order they appear in the sheet, and the
subtiles and megatiles start without properties. That is fine for a tileset of your own, but the game refers to the
subtiles of its tilesets by number. To replace a tileset of the game, keep its numbers and properties (see
[Updating a Tileset from a Sheet](updating-from-a-sheet.md) for the details):

- In the tool, open the tileset, select the palette to use, and use Tileset > Update from Sheet with your sheet.
- On the command line, pass the TIL of the tileset with `--til`. The SOL and AMP next to it are used too:

```sh
# the cathedral from a repainted sheet, with a palette made from it (mymod/levels/l1data/l1.pal)
D1GraphicsTool convert l1.png mymod/levels/l1data/l1.cel --til levels/l1data/l1.til
```

## Saving

File > Save As writes the CEL, and the MIN, TIL, SOL and AMP of the same name next to it. Save the palette with
Color > Save Palette As.

To replace a level of the game in a mod, use the names of the game: `levels/l1data/l1.cel` and its other files for the
cathedral, with the palette saved as `l1_1.pal` to `l1_4.pal` (the game picks one of the four for each level, so save
it four times or make four variants), or `levels/towndata/town.pal` for the town. See
[Setting Up for Modding](../../getting-started/mod-setup.md) for where the files of a mod go.

The new tileset has no special frames yet, and the subtiles and megatiles have no properties: walls don't block the
player and the automap is empty. Set them in the Tile properties and MegaTile properties tabs of the main window, see
[Tileset Properties](tileset-properties.md).
