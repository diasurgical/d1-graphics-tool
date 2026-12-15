# Working with TRN Files

The Ghoul and Rotfeast the Hungry use the Zombie's frames. A color translation gives the Ghoul blue skin and
Rotfeast red stripes. The game stores these translations in TRN files.

## What a translation is

A TRN file contains 256 bytes, one for each [palette index](the-palette.md). Each byte gives the index to draw in
place of the original. The built-in `_null.trn` maps every index to itself, leaving the image unchanged.

For example, mapping 192–207 to 176–191 replaces one ramp with another. Matching the shades in order preserves the
shading as the light changes.

![The Zombie, the Ghoul, the Rotting Carcass, the Black Death, and Rotfeast the Hungry](../../assets/images/palettes/zombie-variants.png)

Monster variants keep their translations beside the graphics. In `monsters/zombie`, the Ghoul uses `bluered.trn`,
the Rotting Carcass uses `grey.trn` and the Black Death uses `yellow.trn`. The game applies this translation once
when the level loads. It changes any destination index of 255 to 0, so those pixels appear black.

Unique monsters get a second translation at draw time. For example, Rotfeast uses `monsters/monsters/eth.trn` on top
of the Zombie's colors.

Some spells also use translations. Stone Curse uses `plrgfx/stone.trn` for petrified monsters. Infravision uses
`plrgfx/infra.trn` for monsters that would otherwise be invisible.

## Previewing monster variants

When you open a CL2 or CLX, the tool loads the TRNs in its folder into the Translation panel and the effects into
Unique translation. Each pixel passes through Translation first, then Unique translation, then the palette.

For a monster, choose a name from the Variant dropdown to set both panels. "Original colors" resets both to
`_null.trn`. Choose "Show translated colors" in the upper-right corner of the Translation panel to see which entries
change.

![The Zombie as the Ghoul, with the colors that bluered.trn changes](../../assets/images/palettes/variant.png#only-light)
![The Zombie as the Ghoul, with the colors that bluered.trn changes](../../assets/images/palettes/variant-dark.png#only-dark)

The Variant list comes from `monsters` and `uniqueMonsters` in the [game data](../../reference/game-data.md). Add
your variants there, or open File > Settings and set Monster variants to a folder containing `monstdat.tsv` and
`unique_monstdat.tsv`. You can use DevilutionX's `assets/txtdata/monsters` folder or your mod's copy.

## Creating and editing a translation

To give the Zombie blue-gray skin, map indices 192–207 to 176–191.

1. Choose File > Open and select `monsters/zombie/zombien.cl2`. In the Palette panel, choose "Show all frames hits"
   to see the colors in use.
2. Choose Color > New Translation or click New in the Translation panel. Save the file as `monsters/zombie/blue.trn`
   in your mod folder. Initially, the colors stay the same.
3. In the Translation panel, drag from 192 to 207.
4. Click Pick next to Index. When the Palette panel shows all the colors, click 176 to set the start of the new
   range.

    ![Picking the new colors in the Palette panel](../../assets/images/palettes/pick.png#only-light)
    ![Picking the new colors in the Palette panel](../../assets/images/palettes/pick-dark.png#only-dark)

    The tool maps 192 to 176, 193 to 177 and so on through 207 to 191.

    ![The Zombie with its skin translated to the blue-grey ramp](../../assets/images/palettes/edited.png#only-light)
    ![The Zombie with its skin translated to the blue-grey ramp](../../assets/images/palettes/edited-dark.png#only-dark)

5. Click Save in the Translation panel or choose Color > Save Translation.

To map the entire selection to one color, enter its index after `>` and press Enter. Clear restores the original
mapping for the selection. Monster TRN converts destinations of 255 to 0 to match the game's handling of monster
variants. Edit > Undo reverses each change.

Use shared colors from [128–255](the-palette.md#picking-colors-that-survive-palette-switches) for monsters. Match
ramps of equal length, starting with the brightest shade in each. For a unique monster, choose Color > New Unique
Translation and follow the same steps in the Unique translation panel.

To assign the translation in DevilutionX, omit the `.trn` extension in both of these fields.

- For a monster type, enter the path relative to `monsters` in the `trnFile` column of `monstdat.tsv`. For this
  example, enter `zombie\blue`.
- For a unique monster, put the file in `monsters/monsters` and enter its base name in the `trn` column of
  `unique_monstdat.tsv`.

## Apply Translation

Choose Sprite > Apply Translation to write both translations into every frame. The tool then resets both panels to
`_null.trn`. Save the sprite to keep the changes or choose Edit > Undo to revert them.

Use this command when you want a sprite to keep its new colors without loading a TRN. You can also move pixels away
from level-specific or [cycling colors](color-cycling.md#keeping-cycling-colors-out-of-art), or free an index for a
[load screen progress bar](../fonts/creating-a-load-screen.md#making-a-load-screen).

Apply Translation works only on sprites. To recolor a tileset, export a sheet, edit its colors and [update the
tileset from the sheet](../tilesets/updating-from-a-sheet.md).
