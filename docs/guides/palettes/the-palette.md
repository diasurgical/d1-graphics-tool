# The Palette

Each pixel stores a number from 0 to 255. That number, or index, selects a color from the current palette.
Everything on screen shares that palette, so changing one entry changes every pixel that uses it.

## Two halves

When you enter a level, the game loads its palette. Indices 0–127 hold the level colors used by the tileset. Indices
128–255 stay the same across levels so that characters, items, spells and the interface keep their colors.

![The palettes of the cathedral, the caves, hell and the town](../../assets/images/palettes/game-palettes.png)

From left to right, the palettes are `l1_1.pal` (cathedral), `l3_1.pal` (caves), `l4_1.pal` (Hell) and `town.pal`.
Compare the colors on either side of the gap in each palette.

| Level | Palettes |
| --- | --- |
| Town | `levels/towndata/town.pal` |
| Cathedral | `levels/l1data/l1_1.pal` to `l1_4.pal` |
| Catacombs | `levels/l2data/l2_1.pal` to `l2_4.pal` |
| Caves | `levels/l3data/l3_1.pal` to `l3_4.pal` |
| Hell | `levels/l4data/l4_1.pal` to `l4_4.pal` |
| Crypt (Hellfire) | `nlevels/l5data/l5base.pal` |
| Nest (Hellfire) | `nlevels/l6data/l6base2.pal` to `l6base5.pal` (`l6base1.pal` to `l6base4.pal` with DevilutionX's alternate nest art option) |

For levels with four palettes, the game picks one at random each time it generates a level. Some quests have their
own palettes, such as `l3pfoul.pal` for the poisoned water supply.

[Load screens](../fonts/creating-a-load-screen.md) can use all 256 entries for their own artwork, and
[menus](../fonts/creating-a-menu.md#the-palette) 80 of them.

When you [open a file](../../getting-started/opening-files.md#palettes-and-translations), the tool selects its
palette. The Palette panel lists other matching palettes in the dropdown.

## Which colors a graphic uses

Choose "Show all frames hits" in the upper-right corner of the Palette panel to hide unused entries. This monster
uses only the shared colors and black (index 0).

![A monster with the palette hits shown: only colors from 128 up, and black](../../assets/images/palettes/monster-hits.png#only-light)
![A monster with the palette hits shown: only colors from 128 up, and black](../../assets/images/palettes/monster-hits-dark.png#only-dark)

Players, items, [townspeople](../npcs/how-towners-work.md#colors) and spells follow the same rule. Objects that appear
in only one kind of level can also use its local colors. Examples include doors, crypt urns and sarcophagi.

## Lighting

The game darkens a pixel by moving along a sequence of shades called a ramp. Each ramp starts bright and ends near
black. Once the pixel runs past the last shade, the game draws it in black.

| Indices | Ramps | Change in shade |
| --- | --- | --- |
| 1–127 | One ramp of 15, then seven of 16 | One step per light level |
| 128–159 | Four ramps of 8 (blue, red, yellow and orange) | One step every two light levels |
| 160–255 | Six ramps of 16 | One step per light level |

![A cathedral megatile at light levels 0, 3, 6, 9 and 12](../../assets/images/palettes/lighting.png)

There are 16 light levels, from fully lit to black. Highlights at the start of a ramp stay visible longer than
shadows near the end. Use shades from the same ramp for a single surface. Mixing ramps can make the surface change
hue as a light passes over it. See [Tileset colors](../tilesets/how-tilesets-work.md#colors) for more on building
ramps, and [A High-Contrast Palette](high-contrast-palette.md) for a mod that changes every ramp of a level at once.

To check a palette before trying it in the game, open a tileset and set **Light** below the view to a light level.
Try a few: a good ramp darkens evenly, without changing hue. Cathedral and catacombs tilesets use Caves (L3) in the
dropdown next to it, which has the same lighting. Light only changes the view, so exports keep the full colors.

To fix an uneven ramp, double-click one of its colors in the Palette panel to select it, click **Adjust...** and turn on
**Even steps to black**. The sliders above it change the hue, saturation and brightness of the ramp.

Town has no dynamic lighting, so its local colors don't need ramps. Hell, the crypt and the nest have [special
lighting rules](color-cycling.md) for some low indices.

## Color 0

Keep index 0 black. The game uses it for fully dark pixels and to fill the margins around levels and load screens.

## The built-in palette

Use `_default.pal` for graphics that appear across levels. It contains black at 0 and the shared colors at 128–255.
Magenta marks the unused entries at 1–127.

In File > Import > Sprite Sheet, set Palette to "The built-in palette". On the [command
line](../../reference/command-line.md), omit `--palette` when converting images to a sprite. Both methods match each
pixel to the nearest shared color or black.

The Clear button in the Palette panel fills selected entries with the Default palette color from File > Settings.
Clear unused entries in a custom palette to make stray pixels easy to spot. The default is magenta.

## Picking colors that survive palette switches

For a sprite that appears on multiple levels, check the first eight rows with "Show all frames hits". If any index
from 1 to 127 appears, [remap those pixels](trn-files.md#apply-translation) to shared colors.

For a tileset or a level-specific object, preview it with each palette for that level. In the caves, Hell, the crypt
and the nest, also check for [cycling colors](color-cycling.md) in areas that should stay still.

If you change indices 128–255, make the same changes in every level palette, including town and quest palettes.
Otherwise items and monsters will change color between levels. [Color > Import Palette from
Image](../../getting-started/main-window.md#palette-translations-and-palette-hits) lets you keep the existing shared
colors.
