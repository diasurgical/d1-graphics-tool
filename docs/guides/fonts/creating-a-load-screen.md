# Creating a Load Screen

While a level loads, the game shows a load screen: a picture of where you're going, with a progress bar that fills
from left to right. This guide shows which files they are, how to make one from your own art with a palette of its
own, and where the progress bar goes.

## The files

Each load screen is a 640×480 CEL with a palette of the same name:

| Shown when entering | Load screen | Progress bar |
| --- | --- | --- |
| A new or saved game | `gendata/cutstart.cel` | Bottom, color 43 |
| The town, and the cathedral down the stairs from the town | `gendata/cuttt.cel` | Bottom, color 43 |
| The cathedral, and most quest levels | `gendata/cutl1d.cel` | Top, color 138 |
| The catacombs, and the Chamber of Bone | `gendata/cut2.cel` | Top, color 254 |
| The caves | `gendata/cut3.cel` | Bottom, color 43 |
| Hell | `gendata/cut4.cel` | Bottom, color 43 |
| Level 16, down the stairs from level 15 | `gendata/cutgate.cel` | Bottom, color 43 |
| A level through a town portal | `gendata/cutportl.cel` | Bottom, color 43 |
| Lazarus' lair, through the red portal | `gendata/cutportr.cel` | Bottom, color 43 |
| The crypt (Hellfire) | `nlevels/cutl5.cel` | Bottom, color 43 |
| The nest (Hellfire) | `nlevels/cutl6.cel` | Bottom, color 43 |

The palette is next to the CEL, e.g. `gendata/cutl1d.pal`. The Hellfire ones are in `hellfire.mpq`, the others in
DIABDAT.MPQ. Open one with File > Open (see [Opening Files](../../getting-started/opening-files.md)) to see it: the tool
selects its palette.

The palette of a load screen is its own, all 256 colors of it: nothing else is on the screen while the level
loads, so unlike a level, the load screen doesn't share colors with the items, monsters or the menus. Keep color 0
black, as the game fills the rest of the screen with it.

DevilutionX can also show a wider picture on wide screens: `gendata/cutl1dw.clx` and so on (`nlevels/cutl5w.clx` for
the crypt), drawn centered behind the CEL with the same palette, see [Wide screens](#wide-screens).

## The progress bar

The game draws the progress bar as a rectangle of one color of the palette over the picture, 534 pixels wide and 22
high, from x 53. At the top it is at y 37, at the bottom at y 421. It grows from the left as the level loads.

So the picture needs two things for it:

- **Room for the bar.** The load screens of the game frame it with a thin border, from about 48,32 to 592,64 at
    the top or 48,416 to 592,448 at the bottom. Draw something like it, or leave the area plain.
- **A color for the bar.** The bar is drawn with the color at that index of the palette (138 for the cathedral, see
    the table), so that index has to hold the color you want for the bar, and no other pixel of the picture may use
    it, or those pixels would have the color of the bar too.

![The load screen with its progress bar half way](../../assets/images/loadscreens/progress-bar.png)

## Making a load screen

The tool works with pictures in 256 colors. Paint the picture in a paint program at 640×480, then reduce it to 256
colors and save it as an 8-bit PCX (in GIMP: Image > Mode > Indexed with 256 colors, then File > Export As with a
`.pcx` name). Leave pure green (0, 255, 0) out of it, as the tool takes that color as transparent in a PCX.

The steps below make the cathedral's load screen (`cutl1d`); for another one, use its color from the table.

1. **Open the picture.** File > Open, and pick the PCX. It opens with its own palette, listed in the Palette panel
    by the name of the file.
2. **Look at the bar's color.** Click color 138 in the Palette panel and set the dropdown at the top right to "Show
    all frames hits", which hides the colors that the picture doesn't use. If 138 is still shown, the picture uses
    it:

    ![The load screen opened with its own palette, color 138 selected and in use](../../assets/images/loadscreens/opened.png#only-light)
    ![The load screen opened with its own palette, color 138 selected and in use](../../assets/images/loadscreens/opened-dark.png#only-dark)

3. **Free the color.** If the picture uses color 138, move its pixels to the color closest to it, as in
    [Restoring the Original Menu Fonts](restoring-original-fonts.md#converting-a-font):
    1. Color > New Translation, and save it anywhere.
    2. Click color 138 in the Translation panel, click Pick next to Index, then click a color of the Palette panel
        that looks the same.
    3. Sprite > Apply Translation. The pixels now use the other color, and 138 is hidden in the Palette panel.
4. **Set the bar's color.** Click color 138 in the Palette panel, click Pick next to Color and choose the color of
    the bar.

    ![Color 138 set to the green of the bar, and no longer used by the picture](../../assets/images/loadscreens/bar-color.png#only-light)
    ![Color 138 set to the green of the bar, and no longer used by the picture](../../assets/images/loadscreens/bar-color-dark.png#only-dark)

5. **Save the palette.** Color > Save Palette As, and save it as `gendata/cutl1d.pal` in your mod folder.
6. **Save the picture.** File > Save As, and save it as `gendata/cutl1d.cel` next to it.

Load the mod in the game and take the stairs from the first level of the cathedral to the second to see it (the
stairs from the town show the town's load screen).

## Wide screens

On a screen wider than 640 pixels, DevilutionX fills the sides with black, or with the wide picture if there is one:
`gendata/cutl1dw.clx` for `cutl1d` and so on. The wide picture is drawn centered, with the CEL over its middle, and
with the palette of the CEL. The wide pictures of DevilutionX are 1366×480.

As both use one palette, make them together: paint the wide picture, reduce it to 256 colors, and cut the middle
640×480 out of it for the CEL. Then, after the steps above, use File > Import > Sprite Sheet with the wide picture,
Frames 1 and the palette you saved (`gendata/cutl1d.pal`), and save it as `gendata/cutl1dw.clx`. The import changes
each color of the picture to the nearest color of the palette, so check with the palette hits that it doesn't use the
bar's color, and free it as above if it does.
