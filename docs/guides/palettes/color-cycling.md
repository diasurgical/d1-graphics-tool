# Color Cycling

Diablo animates lava and water in the caves by rotating a range of [palette entries](the-palette.md). The pixels
keep their indices while the colors change.

![Lava in the caves, with colors 1-31 cycling](../../assets/images/palettes/caves-cycling.gif)

## Which levels cycle which colors

At normal speed, the game runs 20 ticks per second.

| Level | Indices | Effect | Frequency |
| --- | --- | --- | --- |
| Caves | 1–31 | Lava and water | Every tick |
| Hell | 1–31 | Blood pulsing on walls | Every tick, through the light tables |
| Crypt (Hellfire) | 1–15 and 16–31 | Lava and glowing lamps | Every other tick for 1–15, every tick for 16–31 |
| Nest (Hellfire) | 1–8 and 9–15 | Bubbles and waves in ponds | Every third tick |

Town, the cathedral and the catacombs have no cycling colors. In DevilutionX, you can disable Color Cycling in the
Graphics settings to see the original palette colors.

Each range loops independently. In the caves, a pixel at index 5 takes the color from 6, then 7, and eventually
wraps from 31 to 1. In the crypt and nest, each entry takes the preceding color. When painting a gradient, check
that the last shade blends back into the first.

Lighting also varies by level.

- In the caves, lava darkens with distance from the player just like the surrounding rock.
- In the crypt and nest, indices 1–15 stay bright even in darkness.
- In Hell, the game cycles the light tables. Indices 1–16 display their own colors at full brightness, then 17–31
  repeat shades 15 down to 1. This reversal makes the blood pulse. The actual palette colors at 17–31 never appear.

The poisoned water supply starts with `l3pfoul.pal`. When you finish the quest, the game switches to `l3pwater.pal`
one color per tick, then resumes cycling.

## Previewing color cycling

Select the level's palette first. The preview cycles whatever colors are loaded, so choosing the caves with a
cathedral palette will cycle shades of gray.

Choose Caves (L3), Hell (L4), Crypt (L5) or Nest (L6) beside Play. Built-in tileset names select the
corresponding level automatically. Set the delay to 50 ms for normal game speed, then click Play.

For a tileset, set **Light** to preview a light level as well, from 0 (fully lit) to 15 (darkest). In Hell, it shows
the blood shades as the game does even when stopped. With Light off, the Hell preview uses full brightness.

![The caves tileset with a lava megatile while the colors cycle](../../assets/images/palettes/cycling.png#only-light)
![The caves tileset with a lava megatile while the colors cycle](../../assets/images/palettes/cycling-dark.png#only-dark)

For tilesets, Play cycles only the colors. For sprites, it also plays the current frame group. Choose Normal to play
a sprite without cycling.

Watch the entries move in the Palette panel. Stop restores their original order. Saving during playback always
writes the original palette.

## Keeping cycling colors out of art

If a cave wall shimmers like lava, check which indices it uses. In the Palette panel, choose "Show all frames hits"
for the whole graphic or "Show current MegaTile hits" for one megatile. Compare the visible entries in the first two
rows with the table above.

Importing a sheet by nearest color can assign a cycling index to a stationary object. To control the indices
yourself, [paint an 8-bit sheet with the level palette](../tilesets/creating-a-tileset.md#choosing-the-colors). For
a sprite, map each unwanted cycling index to a similar shade at 32 or higher, then choose [Sprite > Apply
Translation](trn-files.md#apply-translation). For items, monsters and spells, stick to the shared colors at 128–255
and black at 0.

To animate a new lava floor, paint successive bands with consecutive indices from the level's cycling range. Click
Play to check the direction of flow and the transition between the last and first shades.
