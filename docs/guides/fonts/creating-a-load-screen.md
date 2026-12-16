# Creating a Load Screen

Each load screen uses a 640×480 CEL and a PAL file with the same base name. The game draws the progress bar over the
image, so leave space for it and reserve its palette index before you start painting. To make the picture from 3D models,
see [Rendering a Load Screen](../3d-rendering/rendering-a-load-screen.md).

## The files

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

The Hellfire screens are in `hellfire.mpq`. The others are in `DIABDAT.MPQ`. When you [open a
CEL](../../getting-started/opening-files.md), the tool selects the matching palette from the same folder. For
example, `gendata/cutl1d.cel` uses `gendata/cutl1d.pal`.

Load screens have their own 256-color palettes. Keep index 0 black because the game uses it to fill the area around
the image. For DevilutionX, you can also [extend the artwork to fill wide screens](#wide-screens).

## The progress bar

The bar fills from left to right. At full width it measures 534×22 pixels. Its left edge is at x = 53. The top edge
is at y = 37 for the upper bar or y = 421 for the lower bar.

The original screens have a thin border around the bar, roughly from (48, 32) to (592, 64) at the top or (48, 416)
to (592, 448) at the bottom. You can draw a similar border or leave the area plain.

![Load screen with a half-full progress bar](../../assets/images/loadscreens/progress-bar.png)

## Making a load screen

This example replaces the cathedral screen, `cutl1d`. For another screen, use the filename and color index in the
table.

Paint a 640×480 image and export it as an 8-bit PCX. In GIMP, choose Image > Mode > Indexed, set the maximum to 256
colors, then use File > Export As with a `.pcx` extension. Avoid pure green (0, 255, 0). The tool treats it as
transparent in PCX files.

1. Choose File > Open and select the PCX. Its palette appears under the filename in the Palette panel.
2. Select index 138 in the Palette panel. In the upper-right dropdown, choose "Show all frames hits". If 138 stays
   visible, changing the bar color will also recolor parts of the picture.

    ![The load screen opened with its own palette, color 138 selected and in use](../../assets/images/loadscreens/opened.png#only-light)
    ![The load screen opened with its own palette, color 138 selected and in use](../../assets/images/loadscreens/opened-dark.png#only-dark)

3. If the picture uses index 138, [remap those pixels](restoring-original-fonts.md#converting-a-font) to a similar
   color.
    1. Choose Color > New Translation and save the TRN in a temporary location.
    2. Select 138 in the Translation panel. Click Pick next to Index, then click the closest matching color at
       another index in the Palette panel.
    3. Choose Sprite > Apply Translation. Index 138 should disappear from the list of used colors.
4. Switch back to "Show all colors" in the Palette panel. Select 138, click Pick next to Color and choose a color
   for the bar.

    ![Color 138 set to the green of the bar, and no longer used by the picture](../../assets/images/loadscreens/bar-color.png#only-light)
    ![Color 138 set to the green of the bar, and no longer used by the picture](../../assets/images/loadscreens/bar-color-dark.png#only-dark)

5. Choose Color > Save Palette As and save `gendata/cutl1d.pal` in your mod folder.
6. Choose File > Save As and save `gendata/cutl1d.cel` alongside the palette.

Enable the mod and take the stairs from cathedral level 1 to level 2. The stairs from town use the town screen,
`cuttt.cel`.

## Wide screens

On wider displays, DevilutionX centers a second image behind the CEL to fill the black margins. Its widescreen
images measure 1366×480 and use the same palette as the CEL. On even larger screens the rest stays black, so let the
picture fade to black at its edges. Append `w` to the base name and use the CLX extension,
as in `gendata/cutl1dw.clx` or `nlevels/cutl5w.clx`.

Paint the full image first, reduce it to 256 colors and crop a copy of the center 640×480 for the CEL. Follow the
steps above to save the CEL and its palette.

Use File > Import > Sprite Sheet to import the full image. Set Frames to 1 and select the palette you saved. The
importer matches each pixel to the nearest palette color, so check the bar index again and remap any pixels that use
it. Save the result as `gendata/cutl1dw.clx`.
