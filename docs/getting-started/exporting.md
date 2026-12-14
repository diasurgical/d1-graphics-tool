# Exporting

File > Export (Ctrl+E) writes the open sprite or tileset as images: one image per frame, a sheet with all the frames,
or an animated GIF. Tools > Export All Graphics does the same for every graphic of the game in one go. To turn images
back into game files, see File > Import and Tileset > Update from Sheet.

## The Export dialog

![The Export dialog set up to export the cathedral as 2.5D megatiles with its special frames](../assets/images/getting-started/export-dialog.png#only-light)
![The Export dialog set up to export the cathedral as 2.5D megatiles with its special frames](../assets/images/getting-started/export-dialog-dark.png#only-dark)

Click Browse to select the **Output Folder**, set up the export, and click Export. The images are named after the file,
e.g. `fata_cl2.png` for `fata.cl2`.

- **Format**: PNG keeps the transparent parts transparent, so use it unless you need something else. A format without
    transparency, like JPG or BMP, fills them with black. PCX keeps the palette index of each pixel of a frame and
    stores the palette with it, so it opens with the same colors here and in other palette-based editors.
- **File(s)**: One writes a single image, Multi one image per frame (or tile or megatile), numbered from 0:
    `fata_cl2_frame0000.png` is frame 1.
- **Type**: what is exported. A sprite only has Frame; a tileset also has Tile, Flat MegaTile and 2.5D MegaTile, see
    [Tilesets](#tilesets).
- **Placement**: how a single image is laid out. Grouped puts each group of frames on its own row, so a monster sheet
    has one row per direction. One line and One column put everything in a single row or column. Animated makes an
    animated GIF, see [GIF animations](#gif-animations).
- **Range**: the first and last frame (or tile or megatile) to export, numbered from 1 as in the main window. Leave
    them at 0 for all of them. A single image of part of the file gets the range in its name, e.g.
    `fata_cl2_16_30.png`.

The export uses the colors you see: the selected palette and translations. Select a monster's variant, or another
palette, before exporting to get the graphic in those colors.

## Sheets

A sheet of a sprite has one row per group, from left to right in the order of the frames, so it can be imported again
with File > Import > Sprite Sheet. Frames of different sizes are placed side by side at the top of their row, so a
sheet of them can't be split back into frames; export those with Multi instead.

## GIF animations

With Format GIF and Type Frame, Placement offers **Animated**. One writes the whole range as one animation, and Multi
writes one animation per group, e.g. `fata_cl2_group0000.gif` for the first direction of the attack. **Frame delay**
is how long each frame is shown; GIF stores it in steps of 10 ms. Frames smaller than the largest are drawn at the
bottom left, as the game does.

## Tilesets

A [tileset](../reference/file-formats.md#tilesets) can be exported in four ways:

- **Frame**: the 32×32 frames of the CEL, 31 to a row when grouped. Named `l1_cel.png`.
- **Tile**: the subtiles of the MIN, 15 to a row when grouped. Named `l1_min.png`.
- **Flat MegaTile**: each megatile as its four subtiles side by side (top, right, left and bottom), 4 megatiles to a
    row when grouped. Named `l1_flat_til.png`.
- **2.5D MegaTile**: each megatile as it looks in the game, 8 megatiles to a row when grouped. Named
    `l1_25d_til.png`.

![Megatiles 1 to 4 of the cathedral as flat megatiles](../assets/images/getting-started/flat-megatiles.png)

![The same megatiles as 2.5D megatiles](../assets/images/getting-started/25d-megatiles.png)

Use a flat sheet to edit a tileset. The subtiles don't overlap, so every pixel of every subtile can be drawn, and
File > Import > Tileset Sheet and Tileset > Update from Sheet read it back. Update from Sheet keeps the megatile
numbers and properties, which the game and the DUN files rely on.

Use a 2.5D sheet to see the level as it looks in the game, or as the tiles of a level editor such as Tiled (Tools >
Export Tiled Tilesets makes those for the Tiled kit, see [Setting Up for Modding](mod-setup.md#setting-up-the-tiled-kit)),
with the [special frames](#special-frames) drawn in. It can't be imported, because the subtiles overlap.

### Special frames

Some parts of a level are in a second CEL: the arches of the doorways in the dungeons and the tree tops in town. The
game draws them after the characters, so a character walking through a doorway passes under the arch instead of being
drawn over it. Without them, a megatile looks unfinished: the doorway has no arch and the tree has no top.

The 2.5D MegaTile export can draw them in. Tick **Special frames** and select the CEL with them, e.g. `l1s.cel` for
`l1.cel`; it's filled in if it is next to the tileset. Do this for a sheet meant for a level editor, so that the level
looks complete while you map it. Tools > Export Tiled Tilesets always draws them in.

![Two megatiles of the cathedral without and with their special frames](../assets/images/getting-started/special-frames.png)

Which subtiles get which special frame is listed in the [game data](../reference/game-data.md) for the town, the
cathedral, the catacombs and the crypt, so leave **Special map** empty for those. For a tileset of your own, select a
text file that lists them, see [Special frames](../reference/command-line.md#special-frames) for its format.

## Exporting every graphic

Tools > Export All Graphics writes every CEL, CL2, CLX and PCX file of the game as an image, to browse the graphics or
use them as a reference. The `DIABDAT.MPQ` of File > Manage MPQs is filled in as the source.

![The Export All Graphics dialog](../assets/images/getting-started/export-all.png#only-light)
![The Export All Graphics dialog](../assets/images/getting-started/export-all-dark.png#only-dark)

- **Source**: `DIABDAT.MPQ`, or the folder it's extracted to. Folder... and MPQ... select one or the other. An MPQ
    doesn't have to be extracted first.
- **Output folder**: where the images go, in the same folders as in the source.
- **Format**: the image format, as in the Export dialog.

Click Export; the list below shows each file as it's written, and with which palette. Closing the dialog during the
export cancels it. Each graphic is drawn with the palette it opens with (see
[Opening Files](opening-files.md#palettes-and-translations)), and keeps its extension in the name, as some files
differ only in that: `monsters/fat/fata.cl2` becomes `monsters/fat/fata.cl2.png`.

- A sprite becomes a sheet with one row per group.
- A tileset becomes a sheet of flat megatiles, 4 to a row, e.g. `levels/l1data/l1.cel.png`.
- A sprite that doesn't fit a sheet, because its frames differ in size or its groups in length, becomes a folder of
    frames, e.g. `data/inv/objcurs.cel/` with `objcurs_cel_frame0000.png` and on.

The export of Diablo's `DIABDAT.MPQ` ends with 2 files that could not be exported: `monsters/darkmage/dmagew.cl2`
has no picture in it, and `monsters/unrav/unravw.cel` is a leftover next to `unravw.cl2`. The game uses neither.

The same export is available on the [command line](../reference/command-line.md) as `D1GraphicsTool convert --all`.
