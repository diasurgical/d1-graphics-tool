# Classes and Spells

This guide changes what a hero starts with and how they grow, adds a new class, and sets what spells cost and who can
learn them.

!!! note "DevilutionX 1.6"
    This page is about DevilutionX's development version, which will be released as 1.6.

![The Templar, a new class, in the menu for a new hero](../../assets/images/data/new-class.png)

## Starting attributes and growth

Each class has a folder in
[`txtdata/classes`](https://github.com/diasurgical/devilutionX/tree/master/assets/txtdata/classes). To change one, copy
the file to the same path in your mod, e.g. `mymod/txtdata/classes/warrior/attributes.tsv`. Keep all rows, in their
order.

| Row in `attributes.tsv` | Value |
| --- | --- |
| `classFlags` | [Abilities](#abilities) |
| `classAvailabilityFlags` | `Retail` for Diablo, `Hellfire` for a class that needs Hellfire |
| `baseStr`, `baseMag`, `baseDex`, `baseVit` | The attributes of a new hero |
| `maxStr`, `maxMag`, `maxDex`, `maxVit` | The highest they can get, without items. At most 255 |
| `blockBonus` | Added to the chance to block, in percent |
| `adjLife`, `adjMana` | Life and mana that every hero of the class has |
| `lvlLife`, `lvlMana` | Life and mana per level |
| `chrLife`, `chrMana` | Life per point of vitality, mana per point of magic |
| `itmLife`, `itmMana` | The same for points that come from items |
| `manaCost` | What the cost of spells is multiplied with |
| `itmRestoreLife`, `itmRestoreMana` | How much potions give, multiplied |
| `splRestoreLife`, `splRestoreMana`, `healOtherRestoreLife` | How much healing spells give, multiplied |
| `baseMagicToHit`, `baseMeleeToHit`, `baseRangedToHit` | The chance to hit before attributes and level |

The life of a hero is `adjLife` + level × `lvlLife` + vitality × `chrLife`. A new warrior has 18 + 1 × 2 + 25 × 2 = 70.
Mana works the same way with magic.

The classes compared:

| | Warrior | Rogue | Sorcerer | Monk | Bard | Barbarian |
| --- | --- | --- | --- | --- | --- | --- |
| Strength, start / most | 30 / 250 | 20 / 55 | 15 / 45 | 25 / 150 | 20 / 120 | 40 / 255 |
| Magic | 10 / 50 | 15 / 70 | 35 / 250 | 15 / 80 | 20 / 120 | 0 / 0 |
| Dexterity | 20 / 60 | 30 / 250 | 15 / 85 | 25 / 150 | 25 / 120 | 20 / 55 |
| Vitality | 25 / 100 | 20 / 80 | 20 / 80 | 20 / 80 | 20 / 100 | 25 / 150 |
| Life per level / vitality | 2 / 2 | 2 / 1 | 1 / 1 | 2 / 1 | 2 / 1 | 2 / 2 |
| Mana per level / magic | 1 / 1 | 2 / 1 | 2 / 2 | 2 / 1 | 2 / 1.5 | 0 / 1 |

### Abilities

`classFlags` is a list of these, separated by commas, or empty:

| Flag | |
| --- | --- |
| `CriticalStrike` | Hits do double damage, in as many of 100 cases as the hero has levels |
| `DualWield` | Can hold two one-handed weapons |
| `IronSkin` | A quarter of the level as extra armor |
| `NaturalResistance` | The level as resistance to everything |
| `TrapSense` | Sees which objects have traps |

## Starting items

In `starting_loadout.tsv`:

| Row | Value |
| --- | --- |
| `skill` | A spell from [`spelldat.tsv`](#spells) that the hero can always cast, for free |
| `spell`, `spellLevel` | A spell the hero already knows, and its level. `Null` and 0 for none |
| `item0` to `item4` | Ids from the first column of `itemdat.tsv`, or `IDI_NONE` |
| `gold` | At most 5000, one pile |

`IDI_HEAL` and `IDI_MANA` are the small potions, `IDI_WARRIOR` a short sword, `IDI_ROGUE` a bow, `IDI_WARRSHLD` a
buckler. You can give a row of `itemdat.tsv` other values to change such an item. Items [added with
Lua](items.md#adding-an-item) can't be used here.

As a skill costs no mana, pick one that isn't too strong. The warrior has `ItemRepair`, the rogue `TrapDisarm`, the
sorcerer `StaffRecharge`, the monk `Search`, the bard `Identify` and the barbarian `Rage`.

Hellfire has its own starting items and attributes for the sorcerer. For a mod that is played with it, start from
[those files](https://github.com/diasurgical/devilutionX/tree/master/mods/hf/txtdata/classes/sorcerer).

## Experience

`txtdata/Experience.tsv` has the experience it takes to get past each level, for all classes:

| Level | Experience |
| --- | --- |
| 1 | 2000 |
| 2 | 4620 |
| 3 | 8040 |

The numbers are totals, so each must be higher than the one before. The last row is the highest level a hero can reach,
50 in the game. Remove rows to lower it, or add some to raise it, up to 255.

How much a hero gains for a monster also depends on their levels: 10 percent less for each level they are above the
monster, and 10 percent more for each one below.

## Adding a class

The example is the Templar, a warrior who knows a holy spell.

1. Copy the folder of the class that comes closest, here `warrior`, to `mymod/txtdata/classes/templar`. It needs all
    five files.
2. Change `attributes.tsv`:

    | Row | Value |
    | --- | --- |
    | `classFlags` | `IronSkin` |
    | `classAvailabilityFlags` | `Retail` |
    | `baseStr`, `baseMag`, `baseDex`, `baseVit` | `25`, `20`, `15`, `25` |
    | `maxStr`, `maxMag`, `maxDex`, `maxVit` | `150`, `120`, `60`, `100` |
    | `chrMana` | `1.5` |

3. Change `starting_loadout.tsv`:

    | Row | Value |
    | --- | --- |
    | `skill` | `Identify` |
    | `spell`, `spellLevel` | `HolyBolt`, `1` |
    | `item4` | `IDI_MANA` |

4. The class looks like a warrior, with `classPath` `warrior` and `classChar` `w` in `sprites.tsv`. To tell them
    apart, set `trn` to `templar` and make the [TRN file](../palettes/trn-files.md) `mymod/plrgfx/templar.trn`. For
    graphics of its own, see [Heroes](../sprites/items-and-players.md#heroes).
5. A class with the graphics of the warrior also needs two other values in `animations.tsv`: `8` for `idleFrames` and `15`
    for `deathFrames`. He has fewer frames with a bow, and when he dies in medium or heavy armor. The game only knows that
    for the warrior himself, a new class would get distorted frames.
6. Make `mymod/txtdata/classes/myclasses.tsv`, with tabs between the columns:

    ```text
    className	folderName	portrait	inv
    Templar	templar	0	inv
    ```

    `portrait` is the picture in the menu: 0 is the warrior, 1 the rogue and 2 the sorcerer. `inv` is the background of
    the inventory, in `data/inv`: `inv`, `inv_rog` or `inv_sor`.

7. Load it in `mymod/lua/mods/mymod/init.lua`:

    ```lua
    local events = require("devilutionx.events")
    local player = require("devilutionx.player")

    events.PlayerDataLoaded.add(function()
      player.addClassDataFromTsv("txtdata\\classes\\myclasses.tsv")
    end)
    ```

`sounds.tsv` has a sound for each line the hero says. They are ids from `sound/effects.tsv`, so a new class speaks with
the voice of another.

Some things are tied to the classes of the game and can't be given to a new one:

- How attributes add to the damage. A new class gets its damage from strength, like the warrior, and is
    half as good with bows.
- The barbarian's strength with axes and the wide swings of some Hellfire classes, and the monk's fighting without
    weapons.

To take a class of the game out of the menu, set its `classAvailabilityFlags` to `Hellfire`. Leave at least two classes in
the menu: with a single one, DevilutionX crashes after you enter the name of a new hero.

!!! warning "Saved heroes"
    A hero is saved with the number of the class, not its name. If the mod is off, or another mod that adds classes comes
    before it, the hero changes class. Keep the order of your classes, and tell players to keep the mod on.

## Spells

The spells are in
[`spells/spelldat.tsv`](https://github.com/diasurgical/devilutionX/blob/master/assets/txtdata/spells/spelldat.tsv).
Hellfire has its own, with 15 more. Keep the rows in order. You can't add a spell, only change one into another.

| Column | Value |
| --- | --- |
| `id` | Only for reading |
| `name` | The name, also of its books, scrolls and staves |
| `soundId` | `CastFire`, `CastLightning`, `CastHealing` or `CastSkill` |
| `bookCost10`, `staffCost10` | The price it adds to a book or staff, divided by 10. At most 255 for staves |
| `manaCost` | The mana it takes at level 1. 255 takes all |
| `manaMultiplier` | How much less it takes for each further level |
| `minMana` | The least it can cost |
| `flags` | `Fire`, `Lightning` or `Magic`, also the color of the book. `Targeted` if you pick where it goes, `AllowedInTown` if it can be cast there |
| `bookLevel`, `staffLevel` | How deep you have to go to find its book or staff. -1 for never |
| `minIntelligence` | The magic it takes to read the book or use the staff |
| `missiles` | What it casts: one or two ids from `missiles/misdat.tsv` |
| `staffMin`, `staffMax` | The charges of a staff |

### What a spell costs

Fireball has `manaCost` 16, `manaMultiplier` 1 and `minMana` 10. It takes 16 mana at level 1, 15 at level 2, and 10 from
level 7 on. The result is multiplied with the `manaCost` of the [class](#starting-attributes-and-growth), but never
goes below `minMana`.

Two spells are special. Firebolt goes down by half of its multiplier. The healing spells cost 2 more for each level of
the hero, and both go by the row of `Healing`.

### Who can learn it

`minIntelligence` is for the first book. For each level the hero already has, the next one needs a fifth more: Fireball
takes 48 magic, then 57, 68 and so on, up to 255. A class whose `maxMag` is lower can't learn the spell any further
without items.

Leave at least one spell with a `bookLevel` of 1 and one with a `staffLevel` of 1. Otherwise the game hangs when it
wants to make a book or staff on the first level.

The damage is part of the missile and can't be changed here.

## Trying it

For a class, start a new hero. To see one at a higher level, use these in a [debug
build](../debug-mode/testing-with-the-console.md):

```lua
dev.player.stats.levelUp(20)
dev.player.stats.setAttrToMax()
dev.player.spells.setLevel(5)
```

`setLevel` gives you all spells at that level, so you can look up the costs in the spell book. With
`dev.player.god(true)` spells are free, so leave it off for this.

Existing heroes keep the attributes, life and items they have. Only what they gain from then on follows the changed
tables.
