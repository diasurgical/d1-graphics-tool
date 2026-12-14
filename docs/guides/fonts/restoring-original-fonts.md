# Restoring the original menu fonts in DevilutionX

DevilutionX ships its own fonts, which cover far more characters than Diablo's. If you'd rather have the original menu
fonts and can do without the extra characters, you can convert them with this tool and load them as a DevilutionX mod.

To make a font from a TrueType or OpenType font instead, see [Importing a Font](importing-a-font.md).

Diablo's menu fonts are in `ui_art` in DIABDAT.MPQ: `fontNN.bin` holds the glyph widths and `fontNNg.pcx` (gold) and
`fontNNs.pcx` (silver) the glyphs. DevilutionX expects a single CLX per size and range of characters, named
`fonts/NN-00.clx` for the first 256 characters. The glyphs are drawn in one set of colors that the game recolors to gold,
silver and the other text colors.

| Original | DevilutionX | Top | Bottom |
|----------|-------------|-----|--------|
| font24g.pcx | fonts/24-00.clx | 3 | 3 |
| font30g.pcx | fonts/30-00.clx | 2 | 5 |
| font42g.pcx | fonts/42-00.clx | 6 | 6 |

`font16` has no DevilutionX counterpart. DevilutionX's other font sizes (12, 22 and 46) are based on the in-game fonts,
which store no glyph widths, so they can't be converted this way.

## Converting a font

1. **Open the gold font.** Load DIABDAT.MPQ with File > Manage MPQs and use File > Open from MPQ to open
    `ui_art/font24g.pcx` (or open it from an extracted copy, with `font24.bin` next to it). It opens as 256 frames, one
    per character, cropped to their widths. You don't need the silver font, as the game makes the silver text from the
    gold one. Use the Frames field to go to a letter, e.g. frame 66 for "A", and the Zoom buttons to get a better look.

    ![font24g.pcx opened, showing the letter A](../../assets/images/fonts/opened.png#only-light)
    ![font24g.pcx opened, showing the letter A](../../assets/images/fonts/opened-dark.png#only-dark)

2. **Move the colors to the ones DevilutionX recolors.** The gold glyphs use colors 176–191, DevilutionX expects
    192–207:
    1. Color > New Translation, and save it anywhere (e.g. `gold-to-base.trn`).
    2. In the Translation panel, click color 176 and drag to 191 to select the gold colors (the 12th row).
    3. Click Pick next to Index, then click color 192 in the Palette panel (the first color of the 13th row). 176–191
        are now drawn as 192–207.

        ![The gold colors of the Translation panel translated to colors 192–207 of the Palette panel](../../assets/images/fonts/translation.png#only-light)
        ![The gold colors of the Translation panel translated to colors 192–207 of the Palette panel](../../assets/images/fonts/translation-dark.png#only-dark)

    4. Sprite > Apply Translation. The colors are now written into the frames, and the translations are reset.

3. **Make room for DevilutionX's line height.** Sprite > Resize Frames, and enter the Top and Bottom from the table
    above. This puts the glyphs on the line where DevilutionX draws text.

    ![The Resize Frames dialog with 3 pixels added at the top and bottom](../../assets/images/fonts/resize-frames.png#only-light)
    ![The Resize Frames dialog with 3 pixels added at the top and bottom](../../assets/images/fonts/resize-frames-dark.png#only-dark)

    The frames are now taller (26 to 32 pixels for `font24g.pcx`), and the glyph is drawn in the new colors:

    ![The letter A after the conversion](../../assets/images/fonts/resized.png#only-light)
    ![The letter A after the conversion](../../assets/images/fonts/resized-dark.png#only-dark)

4. **Save the font.** File > Save As, and save it as `24-00.clx`.

Repeat this for the other sizes. Only the first 256 characters are replaced. Any other characters (e.g. Cyrillic or
Polish letters) are still drawn with DevilutionX's own fonts.

`font42g.pcx` also uses colors outside 176–191 for its shading, which the steps above leave unchanged. These colors are
not recolored with the text, so check the result in the game and translate them to nearby colors in 192–207 if needed.

## Using the fonts in DevilutionX

Put the CLX files in the `fonts` folder of a DevilutionX mod (e.g. `mods/original-fonts/fonts/24-00.clx`), so they
replace the game's fonts of the same names, and enable the mod.
