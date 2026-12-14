# Opening Files

File > Open (Ctrl+O) opens CEL, CL2, CLX and PCX files, and works out the rest from the file and the files next to it.
You can also drop a file on the main window, or pick one from File > Open Recent. For the files in the game's MPQs,
see [Opening an MPQ](opening-mpq.md).

Open is right for nearly every file of the game. If a file doesn't open, or opens garbled, use
[Open As](#open-as) to tell the tool what it is.

## What Open works out

- **Tilesets.** A CEL with a MIN, TIL and SOL of the same name next to it (e.g. `l1.cel` with `l1.min`, `l1.til`
    and `l1.sol`) opens as a [tileset](../reference/file-formats.md#tilesets), together with the AMP if there is one.
    The height of the tiles (8 frames in town and hell, 5 in the other levels) follows from the size of the
    MIN.
- **CEL files.** A CEL that holds several groups of frames opens with its groups. Whether the frames have a clipping
    header is read from the first frame. CEL files don't store the width of their frames, so the tool reads it from
    the clipping header or else guesses it from the frame data. Sprite > Include Header shows what was found, and
    decides whether the header is written when you save the file as a CEL.
- **CL2 and CLX files.** The width of the frames is read from the clipping header of CL2 files and from the frames of
    CLX files. A few files of the game have a clipping header that gives the wrong width, see
    [Frames of the wrong size](#frames-of-the-wrong-size).
- **PCX files.** A PCX opens with its own palette. A menu font (`fontNNg.pcx`, `fontNNs.pcx`) opens as one frame per
    character if its BIN with the glyph widths (`fontNN.bin`) is next to it.

To start from scratch instead, File > New > Sprite and Tileset open an empty sprite or tileset. To get the graphics
out as images, see [Exporting](exporting.md).

## Palettes and translations

The tool also loads the palettes and translations that go with the file, so it looks as it does in the game:

- The palettes that the [game data](../reference/game-data.md) lists for the file, e.g. the palettes of the cathedral
    for the files in `levels/l1data`, and the level palettes for monsters. The first of them is selected.
- Every other PAL in the same folder as the file. If the game data lists no palette for the file, the first of these
    is selected.
- For a CL2 or CLX, every TRN in the same folder, in the Translation panel, and the Variant dropdown with the
    monsters drawn with the file.
- For sprites, the translations the game applies to them when drawing, such as the stone curse, in the Unique
    translation panel.

The files the game data lists are looked up next to the file, and in the MPQs loaded with File > Manage MPQs (see
[Opening an MPQ](opening-mpq.md#loading-the-mpqs)), and so are the PAL and TRN files of the same folder of the game. So
with the game's MPQs loaded, a graphic of a mod folder shows with the palettes of the game.

If none of these is found, the file is shown with the built-in palette (`_default.pal`), whose level colors are
magenta. Load the right palette with Color > Open Palette, or by dropping the PAL on the Palette panel.

## Open As

File > Open As (Ctrl+Shift+O) opens a CEL, CL2 or CLX with the settings you give. Click Browse to select the file.
The dialog fills in what Open would work out, and you change what is wrong:

![The Open As dialog with the cathedral tileset selected](../assets/images/getting-started/open-as.png#only-light)
![The Open As dialog with the cathedral tileset selected](../assets/images/getting-started/open-as-dark.png#only-dark)

**Tileset** chooses whether the file is opened as a tileset. With Auto detect it is one if Browse found a MIN, TIL
and SOL of the same name. Choose YES to open a tileset whose files have other names or are in other folders, and
select them under Tileset Settings. Choose NO to open the CEL as a plain sprite.

**CEL/CL2 File Settings** apply when the file isn't opened as a tileset:

- **Clipped**: whether the frames start with a clipping header. Auto detect reads it from the first frame. Choose YES
    or NO if the file doesn't open, or the frames are garbled from the top.
- **Width**: the width of the frames in pixels, for all frames of the file. Leave it at 0 to read it from the header
    or guess it, and give it for a file that opens with frames of the wrong size, see below.

**Tileset Settings** apply when it is:

- **Width** and **Height**: the size of a tile in frames. Leave them at 0 for 2 frames wide and the height that fits
    the MIN.
- **Til File**, **Min File**, **Sol File** and **Amp File**: the other files of the tileset. The AMP is optional; a
    tileset without one opens with empty automap properties, and Save writes them next to the CEL.

Click Open to open the file with these settings.

## Frames of the wrong size

The frames of a CEL or CL2 are stored as one run of pixels, without the size of the frame. If the tool takes the
wrong width, the same pixels are split into rows of the wrong length: a frame of 96×128 pixels read as 128 pixels
wide comes out 128×96, and looks like several squashed copies side by side, broken into horizontal streaks. A CEL
read with a width that is off by a little comes out sheared into diagonal stripes instead.

For a CL2, the clipping header says where each block of 32 rows starts, which gives the width. That settles it for
nearly every file of the game, but the attack animations of the warrior with a bow have a header made for frames
128 pixels wide, while the frames are 96 wide:

| File | Width |
|------|-------|
| `plrgfx/warrior/wlb/wlbat.cl2` | 96 |
| `plrgfx/warrior/wmb/wmbat.cl2` | 96 |
| `plrgfx/warrior/whb/whbat.cl2` | 96 |

To open one of these, use Open As and enter the width under Width. Open As takes files from a folder, so extract them
from the MPQ first. Saving the file writes a header that matches the frames.

Every other graphic of Diablo and Hellfire opens with the right size. If one of your mod's files opens garbled, look
up its width where the game loads it (in DevilutionX, the `width` columns of the files in `assets/txtdata`, or the
source code) and open it with that width.
