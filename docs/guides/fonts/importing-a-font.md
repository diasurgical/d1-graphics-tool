# Importing a Font

File > Import > Font draws the characters of a TrueType or OpenType font into a sprite, one frame per character,
which you can save as a font for DevilutionX. This guide goes through the import, the size and line DevilutionX
expects, and the colors it recolors. To convert Diablo's own menu fonts instead, see
[Restoring the Original Menu Fonts](restoring-original-fonts.md), a worked example of the same steps.

Check the license of the font before you ship it with a mod.

## How DevilutionX stores its fonts

DevilutionX looks up text in `fonts/NN-XX.clx`:

- **NN** is the size of the font. Each size has its own frame height:

    | Size | Used for | Frame height | Above | Below |
    | --- | --- | --- | --- | --- |
    | 12 | Small text | 20 | 4 | 5 |
    | 22 | Dialog boxes and buttons | 22 | 5 | 4 |
    | 24 | Menu text | 32 | 7 | 8 |
    | 30 | Larger menu text and titles | 38 | 9 | 10 |
    | 42 | Big titles | 54 | 13 | 14 |
    | 46 | The biggest titles | 64 | 15 | 17 |

    Above and Below are the empty rows above and below a capital H in the font of DevilutionX, see
    [Lining up the glyphs](#lining-up-the-glyphs).

- **XX** is the block of 256 Unicode characters the file holds, in hexadecimal: the code point without its last two
    digits. `00` holds U+0000–U+00FF (the English alphabet and the accented letters of Western Europe), `04` Cyrillic,
    `20` punctuation such as dashes, quotes and the euro sign. Blocks past FF get more digits, e.g. `1f6`.

A file has 256 frames, one per character of its block, in order: the character U+0041 ("A") is glyph 65, which the
tool shows as frame 66, as it counts frames from 1. The width of a frame is how far the text moves on after the
character (DevilutionX adds a pixel between characters), and the frames of a file all have the same height.

DevilutionX doesn't use the colors of the glyphs as they are: the text is drawn in colors 192–207 (the shades of
gold in the upper half of the palette), which the game swaps for the color of the text with the TRN files in `fonts`
(`goldui.trn`, `white.trn`, `red.trn`…). The dialog font (size 22) is drawn in color 224 with a black (color 0)
edge, swapped by the `gamedialog*.trn` files.

## Importing the font

1. **Open the import.** File > Import > Font (Ctrl+I), and pick the font file with Browse.
2. **Pick the characters.** Symbols is the block, the XX of the file name: `0` for `NN-00.clx`, `4` for Cyrillic.
    The range next to it shows the characters it covers.
3. **Pick the size.** Size is in points. The frames come out as tall as the line of the font, about a third more
    than the size in pixels (25 pixels for size 19). Pick a size whose capitals are about as tall as those of the
    DevilutionX font you replace: the rows between Above and Below in the table (17 for size 24). You can import
    again with another size until they match.
4. **Leave the color.** The default color is color 195 of the palette, one of the colors the game recolors. Any color
    you pick is changed to the nearest color of the palette, so pick one of 192–207 if you change it.

![The Import Font dialog with FreeSerif Bold at size 19](../../assets/images/fonts/import-font.png#only-light)
![The Import Font dialog with FreeSerif Bold at size 19](../../assets/images/fonts/import-font-dark.png#only-dark)

Import opens the font as a new sprite of 256 frames, drawn with the built-in palette:

![The letter H of the imported font, 18×25 pixels](../../assets/images/fonts/imported-font.png#only-light)
![The letter H of the imported font, 18×25 pixels](../../assets/images/fonts/imported-font-dark.png#only-dark)

The glyphs are drawn in the one color, without smoothing: pixels the font covers by less than half are left out.
DevilutionX's own fonts are shaded with the darker colors of 192–207. To shade the glyphs, export them (File >
Export, see [Exporting](../../getting-started/exporting.md)), paint over them with those colors, and replace the frames
with the painted images (right-click a frame in the main window). To make them look like the fonts of DevilutionX
instead, see [Matching DevilutionX's fonts](#matching-devilutionxs-fonts).

A character the font doesn't have is drawn from another font on your computer, or as a box. The first 32 characters
of block `00` are control characters that the game never draws, so they don't matter, but check the frames of the
characters you need. Don't delete frames, as every frame after it would move to the wrong character.

## Lining up the glyphs

DevilutionX draws the frames from the top of the line, so the glyphs have to sit at the same height in their frames
as in the font they replace. Count the empty rows above and below a capital H (zoom in until you can count the
pixels), and add the difference to the values in the table with Sprite > Resize Frames.

The H above has 4 empty rows above and 4 below in its 25 rows; for size 24 it needs 7 above and 8 below, so add 3 at
the top and 4 at the bottom:

![The Resize Frames dialog with 3 pixels added at the top and 4 at the bottom](../../assets/images/fonts/resize-imported.png#only-light)
![The Resize Frames dialog with 3 pixels added at the top and 4 at the bottom](../../assets/images/fonts/resize-imported-dark.png#only-dark)

The frames are now 32 pixels high, the height of size 24:

![The letter H after resizing the frames, 18×32 pixels](../../assets/images/fonts/imported-resized.png#only-light)
![The letter H after resizing the frames, 18×32 pixels](../../assets/images/fonts/imported-resized-dark.png#only-dark)

Next to DevilutionX's own font, the letters now stand on the same line:

![H, x and g of DevilutionX's font and of the imported font, on the same baseline](../../assets/images/fonts/line-up.png)

Letters that hang below the line (g, p, y) need to fit in the rows below it. If they are cut off in the game, use a
smaller size.

## Saving the font

File > Save As, and save it as `NN-XX.clx` in the `fonts` folder of your mod, e.g. `mymod/fonts/24-00.clx`, see
[Setting Up for Modding](../../getting-started/mod-setup.md). It replaces the font of the game for the characters of its
block; the other blocks are still drawn with the fonts of DevilutionX. For Chinese, Japanese and Korean, and the first
block in Turkish, DevilutionX first looks in a folder of the language, e.g. `fonts/tr/24-00.clx`.

Repeat it for each size and block you want to replace.

## Matching DevilutionX's fonts

The import suits a font in a style of its own. To add characters that DevilutionX lacks, e.g. for a translation, they
should look like the rest of its text: filled with its gold texture and with a dark edge or a bevel. The
[DevilutionX Font Converter](https://github.com/diasurgical/devilutionx-font-converter), which made the newer fonts of
DevilutionX, draws them that way, at the frame height you give it:

```sh
uv run devilutionx-font-converter --font_path MyFont.ttf --output_directory out --font_size 24 --frame_height 32
```

It writes each block as a PCX of 256 glyphs stacked on top of each other, with their widths in a TXT file next to
it (`out/24-04.pcx` and `out/24-04.txt`). DevilutionX converts these to CLX with `pcx2clx` from
[devilutionx-graphics-tools](https://github.com/diasurgical/devilutionx-graphics-tools), and so can you:

```sh
pcx2clx --transparent-color 1 --num-sprites 256 --crop-widths "$(paste -sd , out/24-04.txt)" --output-dir mymod/fonts out/24-04.pcx
```

A block whose glyphs are all equally wide gets no TXT file; leave out `--crop-widths` for it. The CLX opens in this
tool like any other font, to check and touch up the glyphs.

### For Diablo

Diablo itself draws its menus with the PCX fonts in `ui_art` (`font24g.pcx` and so on), whose glyph widths are in a
BIN file next to them, see [File Formats](../../reference/file-formats.md). Saving a font as a PCX with File > Save As
also writes the widths of its frames into the BIN: `font24.bin` for `font24g.pcx`, `<name>.bin` for other names.
Open the font you replace first to see the height and colors of its glyphs, and match them.
