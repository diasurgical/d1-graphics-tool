# A High-Contrast Palette

The cathedral is dark: much of the stone sits in the last shades of its ramps. This guide builds a mod that makes the
cathedral easier to see by changing only its palettes. Every tile, monster and item stays the same.

![The same spot in the cathedral with the original palette and with the high-contrast one](../../assets/images/palettes/high-contrast-game.png)

## What to change

Read [The Palette](the-palette.md) first. Two of its rules decide what the new palette may do:

- **Change only 1–127.** These are the level colors. Colors from 128 up are shared by characters, items, spells and
  the interface, which would change too. Index 0 stays black: shadows and the unlit parts of the level use it.
- **Keep every ramp brightest first.** The game darkens a pixel by moving it along its ramp of 16 shades (8 for
  128–159). If a later shade becomes brighter than an earlier one, that part of the wall lights up as you walk away
  from it.

Making every shade brighter, darker or more colorful in the same way follows both rules: the order of the shades
inside each ramp doesn't change.

The cathedral has four palettes, `levels/l1data/l1_1.pal` to `l1_4.pal`. The game picks one at random for each level,
so the mod replaces all four.

## Steps

1. Open a cathedral file from the game, such as `levels/l1data/l1.cel` (see [Opening
   Files](../../getting-started/opening-files.md)). The tool shows it with `l1_1.pal`, and the dropdown of the Palette
   panel lists `l1_2.pal` to `l1_4.pal`.

2. Choose Color > Export Palette as Image to save the palette as a 16×16 PNG, one pixel per color.

    ![The Color menu with Import Palette from Image and Export Palette as Image highlighted](../../assets/images/palettes/color-menu.png#only-light)
    ![The Color menu with Import Palette from Image and Export Palette as Image highlighted](../../assets/images/palettes/color-menu-dark.png#only-dark)

3. Make the colors stronger. In a paint program, raise the contrast and saturation of the image, the same for every
   pixel. Or run the script below, which does it with numbers you can tune.

4. Choose Color > Import Palette from Image and pick the edited image. The tile in the view changes at once. If the
   image also changed colors from 128 up, the tool asks whether to keep the current ones: keep them.

    ![The cathedral tile with the high-contrast palette: the first eight rows changed, the rest unchanged](../../assets/images/palettes/high-contrast-tool.png#only-light)
    ![The cathedral tile with the high-contrast palette: the first eight rows changed, the rest unchanged](../../assets/images/palettes/high-contrast-tool-dark.png#only-dark)

5. Choose Color > Save Palette As... and save it in your mod as `levels/l1data/l1_1.pal`.

6. Pick `l1_2.pal` in the dropdown of the Palette panel and repeat steps 2 to 5, then do the same for `l1_3.pal` and
   `l1_4.pal`.

## The script

This script needs Python and [Pillow](https://pillow.readthedocs.io/). It reads a palette, changes colors 1–127 and
writes the result. Both files can be PAL files or 16×16 images from Export Palette as Image, so you can skip the
export and import and convert the four game palettes directly.

```python
"""Make a high-contrast copy of a level palette.

usage: python high_contrast.py l1_1.pal mymod/levels/l1data/l1_1.pal
Both files can be a PAL file or a 16x16 image from Color > Export Palette as Image.
Only the level colors 1-127 change. Black (0) and the shared colors 128-255 stay as they are.
"""
import colorsys
import sys

from PIL import Image

LIFT = 0.7        # below 1 brightens the dark shades, so dim areas stay readable
CONTRAST = 1.35   # above 1 pushes the light and dark shades apart
SATURATION = 1.4  # above 1 makes colors stronger, so materials differ more


def read(path):
    if path.lower().endswith('.pal'):
        data = open(path, 'rb').read()
        return [tuple(data[i * 3:i * 3 + 3]) for i in range(256)]
    img = Image.open(path).convert('RGB')
    return [img.getpixel((i % 16, i // 16)) for i in range(256)]


def write(path, colors):
    if path.lower().endswith('.pal'):
        open(path, 'wb').write(bytes(c for color in colors for c in color))
        return
    img = Image.new('RGB', (16, 16))
    for i, color in enumerate(colors):
        img.putpixel((i % 16, i // 16), color)
    img.save(path)


colors = read(sys.argv[1])
for i in range(1, 128):
    r, g, b = (c / 255 for c in colors[i])
    h, l, s = colorsys.rgb_to_hls(r, g, b)
    l = l ** LIFT
    l = min(max(0.5 + (l - 0.5) * CONTRAST, 0.0), 1.0)
    s = min(s * SATURATION, 1.0)
    colors[i] = tuple(round(c * 255) for c in colorsys.hls_to_rgb(h, l, s))
write(sys.argv[2], colors)
```

A PAL file is 256 colors of three bytes each (red, green, blue), so the script reads and writes it directly. To
convert the four palettes, save them from the tool with Color > Save Palette As... or extract them from the game's
MPQ, then run:

```sh
for n in 1 2 3 4; do
  python high_contrast.py l1_$n.pal mymod/levels/l1data/l1_$n.pal
done
```

Each setting changes every shade the same way, so the ramps keep their order. Raise `LIFT` toward 1 to keep the dark
corners dark. Lower `CONTRAST` toward 1 if the bright stone starts to lose detail.

## The mod

The mod holds the four palettes, a `manifest.ini` with its name, and a Lua script. The script can be empty, but the
game only lists a mod folder in Settings > Mods if it has one (see [Putting the mod in
DevilutionX](../../getting-started/mod-setup.md#putting-the-mod-in-devilutionx)):

```
mods/
  highcontrast/
    manifest.ini
    lua/mods/highcontrast/init.lua
    levels/l1data/l1_1.pal
    levels/l1data/l1_2.pal
    levels/l1data/l1_3.pal
    levels/l1data/l1_4.pal
```

```ini
[mod]
name=High Contrast Cathedral
description=Brighter, stronger colors in the cathedral.
author=Me
version=1.0
```

Enable High Contrast Cathedral under Settings > Mods and enter the cathedral. The game loads the palette each time
you enter a level, so there is no need to restart it after you change a palette.

## Other levels

The same script works for the catacombs (`l2data`). Be careful with the others:

- The caves, Hell, the crypt and the nest animate some of their first 32 colors: lava, water, blood and lamps (see
  [Color Cycling](color-cycling.md)). Changing those colors changes the animations too, so leave them out of the
  loop of the script (for the caves, start it at 32).
- The town has no lighting, so its palette has no ramps to keep. Its colors from 128 up are still shared with the
  townspeople.
