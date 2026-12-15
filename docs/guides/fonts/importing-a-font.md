# Importing a Font

File > Import > Font turns a TrueType or OpenType font into a sprite with one frame per character. Check the font
license before distributing it with a mod. For Diablo's PCX fonts, see [Restoring the original menu
fonts](restoring-original-fonts.md).

## How DevilutionX stores its fonts

DevilutionX loads fonts from `fonts/NN-XX.clx`. The first number, `NN`, identifies the size. The table gives the
frame height in pixels for each size. Above and Below count the blank rows around a capital H in the original font.

| Size | Used for | Frame height | Above | Below |
| --- | --- | --- | --- | --- |
| 12 | Small text | 20 | 4 | 5 |
| 22 | Dialog boxes and buttons | 22 | 5 | 4 |
| 24 | Menu text | 32 | 7 | 8 |
| 30 | Larger menu text and titles | 38 | 9 | 10 |
| 42 | Big titles | 54 | 13 | 14 |
| 46 | The biggest titles | 64 | 15 | 17 |

The second number, `XX`, identifies a block of 256 characters. Drop the last two hexadecimal digits of a Unicode
code point to get the block number. For example, `00` covers U+0000–U+00FF, including English and many accented
letters. Block `04` covers Cyrillic and `20` includes punctuation and the euro sign. Higher blocks can have more
digits, as in `1f6`.

The last two digits give the character's position in the file. A (U+0041) is at position 65 in decimal. The tool
numbers frames from 1, so you'll find A in frame 66. All 256 frames have the same height. Each character advances
the text by its frame width plus one pixel of spacing.

For most sizes, DevilutionX recolors palette indices 192–207 using translations in `fonts`, such as `goldui.trn`,
`white.trn` and `red.trn`. The size 22 dialog font uses index 224 with a black outline (index 0) and the
`gamedialog*.trn` translations.

## Importing the font

1. Choose File > Import > Font (Ctrl+I). Click Browse and select the font file.
2. Set Symbols to the block you want. Use `0` for `NN-00.clx` or `4` for Cyrillic. Check the character range beside
   the field.
3. Set Size in points. Aim for the same capital height as the font you're replacing. For size 24, that's 32 − 7 − 8
   = 17 pixels. In the example, FreeSerif Bold at 19 points produces 25-pixel frames with 17-pixel capitals. You may
   need to try several sizes.
4. For this example, keep the default color (index 195). If you choose another shade, check that its nearest palette
   match falls within 192–207.
5. Click Import.

![The Import Font dialog with FreeSerif Bold at size 19](../../assets/images/fonts/import-font.png#only-light)
![The Import Font dialog with FreeSerif Bold at size 19](../../assets/images/fonts/import-font-dark.png#only-dark)

The new sprite uses the built-in palette. Here's the capital H in an 18×25 frame.

![The letter H of the imported font, 18×25 pixels](../../assets/images/fonts/imported-font.png#only-light)
![The letter H of the imported font, 18×25 pixels](../../assets/images/fonts/imported-font-dark.png#only-dark)

The importer draws each glyph in a single color and omits pixels with less than 50% coverage. To add shading,
[export the frames](../../getting-started/exporting.md), paint the darker shades with indices 192–207 and
right-click each frame to replace it. To reproduce the game's gold texture, see [Matching DevilutionX's
fonts](#matching-devilutionxs-fonts).

Check the characters you need. Missing glyphs may appear as boxes or come from another installed font. You can
ignore the first 32 frames of block `00`, which hold control characters. Keep all frames in place. Deleting one
shifts every character after it.

## Lining up the glyphs

DevilutionX aligns the top of each frame with the top of the line. Zoom in on H and count the empty rows above and
below it. Use Sprite > Resize Frames to adjust the padding across all frames.

In this example, H has four blank rows above it and four below. Size 24 needs seven above and eight below, so add 3
pixels at the top and 4 at the bottom.

![The Resize Frames dialog with 3 pixels added at the top and 4 at the bottom](../../assets/images/fonts/resize-imported.png#only-light)
![The Resize Frames dialog with 3 pixels added at the top and 4 at the bottom](../../assets/images/fonts/resize-imported-dark.png#only-dark)

The frame is now 32 pixels high.

![The letter H after resizing the frames, 18×32 pixels](../../assets/images/fonts/imported-resized.png#only-light)
![The letter H after resizing the frames, 18×32 pixels](../../assets/images/fonts/imported-resized-dark.png#only-dark)

Compare H, x and g with the original font to check the baseline.

![H, x and g of DevilutionX's font and of the imported font, on the same baseline](../../assets/images/fonts/line-up.png)

If the game clips the tails of letters such as g, p or y, try a smaller point size.

## Saving the font

Choose File > Save As and save the file in your [mod folder](../../getting-started/mod-setup.md), for example
`mymod/fonts/24-00.clx`. Repeat for each size and block you want to replace. DevilutionX keeps its own fonts for the
remaining blocks.

For Chinese, Japanese and Korean, and for block `00` in Turkish, DevilutionX checks a language folder first. For
example, the Turkish menu font goes in `fonts/tr/24-00.clx`.

## Matching DevilutionX's fonts

If you're adding characters for a translation, the [DevilutionX Font
Converter](https://github.com/diasurgical/devilutionx-font-converter) can give them the same gold texture and dark
outline or bevel as the game's newer fonts. Specify the frame height for the size you're replacing.

```sh
uv run devilutionx-font-converter --font_path MyFont.ttf --output_directory out --font_size 24 --frame_height 32
```

The converter stacks each block's 256 glyphs vertically in a PCX and lists their widths in a TXT file. For Cyrillic,
convert `out/24-04.pcx` and `out/24-04.txt` with `pcx2clx` from
[devilutionx-graphics-tools](https://github.com/diasurgical/devilutionx-graphics-tools).

```sh
pcx2clx --transparent-color 1 --num-sprites 256 --crop-widths "$(paste -sd , out/24-04.txt)" --output-dir mymod/fonts out/24-04.pcx
```

For fixed-width blocks, the converter skips the TXT file. Omit `--crop-widths` and its argument. Open the CLX in the
graphics tool to check the result.

### For Diablo

Diablo uses PCX menu fonts in `ui_art` with a separate [BIN file](../../reference/file-formats.md) for glyph widths.
Open the original font first to check its height and colors. When you save a PCX font with File > Save As, the tool
also writes the widths to `font24.bin` for `font24g.pcx`, or `<name>.bin` for a custom name.
