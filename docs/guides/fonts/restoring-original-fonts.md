# Restoring the original menu fonts in DevilutionX

You can use Diablo's original menu fonts in DevilutionX by converting each gold PCX to a CLX. This replaces the
first 256 characters of each size. DevilutionX still supplies characters in other blocks, including Cyrillic.

For TrueType or OpenType files, see [Importing a font](importing-a-font.md).

The `ui_art` folder in `DIABDAT.MPQ` contains gold (`fontNNg.pcx`) and silver (`fontNNs.pcx`) glyphs. Both use the
widths in `fontNN.bin`. You only need the gold version because DevilutionX recolors a single set of glyphs for all
text colors.

The Top and Bottom columns give the number of pixels to add to each frame to align the text.

| Original | DevilutionX | Top | Bottom |
|----------|-------------|-----|--------|
| font24g.pcx | fonts/24-00.clx | 3 | 3 |
| font30g.pcx | fonts/30-00.clx | 2 | 5 |
| font42g.pcx | fonts/42-00.clx | 6 | 6 |

DevilutionX has no equivalent to `font16`. Sizes 12, 22 and 46 come from in-game fonts that lack glyph widths, so
this method won't work for them.

## Converting a font

1. Load `DIABDAT.MPQ` with File > Manage MPQs. Choose File > Open from MPQ and open `ui_art/font24g.pcx`. If you've
   extracted the PCX, keep `font24.bin` beside it. The tool crops each of the 256 frames to the character's width.
   Enter 66 in Frames and zoom in to inspect the letter A.

    ![font24g.pcx opened, showing the letter A](../../assets/images/fonts/opened.png#only-light)
    ![font24g.pcx opened, showing the letter A](../../assets/images/fonts/opened-dark.png#only-dark)

2. Remap Diablo's gold shades (176–191) to the range DevilutionX recolors (192–207).
    1. Choose Color > New Translation and save the file as `gold-to-base.trn`.
    2. In the Translation panel, drag from 176 to 191 to select the entire 12th row.
    3. Click Pick next to Index, then click 192 at the start of the 13th row in the Palette panel. The selected
       shades now map to 192–207 in order.

        ![The gold colors of the Translation panel translated to colors 192–207 of the Palette panel](../../assets/images/fonts/translation.png#only-light)
        ![The gold colors of the Translation panel translated to colors 192–207 of the Palette panel](../../assets/images/fonts/translation-dark.png#only-dark)

    4. Choose Sprite > Apply Translation to write the new indices into the frames and reset the translations.

3. Choose Sprite > Resize Frames and enter the Top and Bottom values from the table.

    ![The Resize Frames dialog with 3 pixels added at the top and bottom](../../assets/images/fonts/resize-frames.png#only-light)
    ![The Resize Frames dialog with 3 pixels added at the top and bottom](../../assets/images/fonts/resize-frames-dark.png#only-dark)

    For `font24g.pcx`, adding 3 pixels at each edge increases the frame height from 26 to 32 pixels.

    ![The letter A after the conversion](../../assets/images/fonts/resized.png#only-light)
    ![The letter A after the conversion](../../assets/images/fonts/resized-dark.png#only-dark)

4. Choose File > Save As and save the font as `24-00.clx`.

Repeat for sizes 30 and 42 using the filenames and padding in the table. Some shading in `font42g.pcx` falls outside
176–191 and will keep its original color when the text changes color. Check the result in the game and remap those
shades to similar colors in 192–207 if needed.

## Using the fonts in DevilutionX

Put the CLX files in your mod's `fonts` folder, for example `mods/original-fonts/fonts/24-00.clx`, then enable the
mod.
