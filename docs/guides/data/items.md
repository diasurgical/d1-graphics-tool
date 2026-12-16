# Items

This guide adds a new item with its own icon and drop animation, and a unique version of it. It also explains the
values of items, and how prefixes and suffixes are made.

!!! note "DevilutionX 1.6"
    This page is about DevilutionX's development version, which will be released as 1.6.

![Three clubs with a new icon in the inventory, and the description of the unique one](../../assets/images/data/item-in-inventory.png)

## Adding an item

The example is the club from [Rendering an Item](../3d-rendering/rendering-an-item.md). You need two CEL files:

| File | |
| --- | --- |
| `mymod/data/inv/club.cel` | The icon: one frame, in one of [these sizes](../sprites/items-and-players.md#the-size-of-an-icon) |
| `mymod/items/club.cel` | It dropping to the ground: one group, 96 pixels wide. The last frame is how it lies there |

To make them from images with the [command line](../../reference/command-line.md):

```sh
D1GraphicsTool convert icon.png mymod/data/inv/club.cel
D1GraphicsTool convert drop/ mymod/items/club.cel
```

Then add the item in `mymod/lua/mods/mymod/init.lua`:

```lua
local events = require("devilutionx.events")
local items = require("devilutionx.items")

events.ItemDataLoaded.add(function()
  local icon = items.registerCursorGraphic("data\\inv\\club", 28)
  items.registerDropGraphic(icon, "items\\club", 13)

  items.addItemData({
    {
      name = "Ironwood Club",
      shortName = "Club",
      class = items.ItemClass.Weapon,
      equipType = items.ItemEquipType.OneHand,
      itemType = items.ItemType.Mace,
      cursorGraphic = icon,
      uniqueBaseItem = 120,
      minMonsterLevel = 2,
      durability = 32,
      minDamage = 2,
      maxDamage = 7,
      minStrength = 15,
      value = 120,
    },
  }, 52000)
end)
```

- `registerCursorGraphic` takes the path without `.cel` and the width of the icon, and returns its number.
- `registerDropGraphic` takes that number, the path and the number of frames. Leave it out, and the item drops like
    others of its type.
- `registerItemSounds(icon, invSound, dropSound)` changes its sounds, with ids of `audio.SfxID`. Without it they follow
    from the type too.

Register graphics in the `ItemDataLoaded` handler as here, not outside of it. There is room for about 26 icons, for all
mods together.

The list can hold more items, each in its own `{ }`. The item is now found in the dungeon and sold by Griswold like any
other, and can be magic or unique.

### The number at the end

52000 is the number of the first item in the list, the next one is 52001 and so on. The saved game knows your items by
it:

- Pick a high number that no other mod uses. If two items have the same one, the game stops with an error.
- Never change it, and only add to the end of the list. Otherwise the items in saved games turn into others.
- Without your mod, its items are removed when a game is loaded.

### From a table

If your items use icons of the game, you can keep them in a file instead. It has the header and columns of
`itemdat.tsv`:

```lua
items.addItemDataFromTsv("txtdata\\items\\myitems.tsv", 52100)
```

A new icon can only be given from Lua, as it has no name to enter in the table.

## The values of an item

To change an item of the game, copy
[`itemdat.tsv`](https://github.com/diasurgical/devilutionX/blob/master/assets/txtdata/items/itemdat.tsv) to
`mymod/txtdata/items/` and edit its row. Keep the rows in order. These are its columns, and the names in `addItemData`:

| Column | Value |
| --- | --- |
| `id` | Not in Lua. A name for items the game refers to, such as what heroes start with |
| `dropRate` | 1 for most items, 2 for twice as often, 0 for never. An item with 0 isn't sold either |
| `class` | `Weapon`, `Armor`, `Misc`, `Gold` or `Quest` |
| `equipType` | Where it is worn: `One-handed`, `Two-handed`, `Armor`, `Helm`, `Ring`, `Amulet`, `Belt` or `Unequippable`. In Lua, `OneHand`, `TwoHand` and `Unequipable` |
| `cursorGraphic` | The icon, see [Giving an item another icon](../sprites/items-and-players.md#giving-an-item-another-icon) |
| `itemType` | `Sword`, `Axe`, `Bow`, `Mace`, `Shield`, `LightArmor`, `MediumArmor`, `HeavyArmor`, `Helm`, `Staff`, `Ring`, `Amulet`, `Misc` or `Gold`. Decides how the hero holds it, how it drops and sounds, and which prefixes it can have |
| `uniqueBaseItem` | Links it to its [unique items](#unique-items). `NONE` if it has none |
| `name`, `shortName` | The short name is used when the full name of a magic item is too long |
| `minMonsterLevel` | The least level of a monster that drops it. Chests and the floor count twice the dungeon level |
| `durability` | 0 for items that don't wear out |
| `minDamage`, `maxDamage`, `minArmor`, `maxArmor` | Armor is a random number in between |
| `minStrength`, `minMagic`, `minDexterity` | What it takes to use it |
| `specialEffects` | An effect of every one of them, such as `RandomStealLife` |
| `miscId` | What it does when used, for potions, scrolls, books and so on: `HEAL`, `FULLMANA`, `SCROLL`. `NONE` for equipment |
| `spell` | The spell of a scroll |
| `usable` | `true` if it can be used, and go in the belt if it is small enough |
| `value` | The price in gold, before magic |

What you leave out in `addItemData` is 0, `None` or `false`. Only `dropRate` is 1. Numbers can't be over 255, except for
the value, which goes up to 65535.

!!! warning "Turning items off"
    With `dropRate` 0 for many items, keep at least one with a low `minMonsterLevel` of each `itemType`, the potions,
    scrolls and books, and a few up to level 7 for Griswold. The game crashes when nothing fits. Also keep Breast Plate,
    Long Battle Bow, War Staff, Bastard Sword and Battle Axe: the slain hero on level 9 has one of them, and the game
    freezes if it can't be found.

## Unique items

A unique item is an item with a name and fixed powers. It can turn up in place of any item that has the same
`uniqueBaseItem`. To add one for the new club:

```lua
events.UniqueItemDataLoaded.add(function()
  items.addUniqueItemData({
    {
      name = "Splinterbane",
      uniqueBaseItem = 120,
      cursorGraphic = 255,
      minLevel = 2,
      value = 2500,
      powers = {
        { type = items.ItemEffectType.ToHit, value1 = 10, value2 = 10 },
        { type = items.ItemEffectType.DamagePercent, value1 = 50, value2 = 50 },
        { type = items.ItemEffectType.Strength, value1 = 5, value2 = 5 },
      },
    },
  }, 52000)
end)
```

- **`uniqueBaseItem`** is a number in Lua. For a new kind of item pick one from 100 to 126, and enter the same for the
    item and its uniques.
- **`cursorGraphic`** is an icon from `registerCursorGraphic`, or 255 to look like the normal item. Without it, the item
    looks like a mana potion.
- **`minLevel`** is the least level of the monster that drops it.
- **`powers`** has up to six. The value is a random number from `value1` to `value2`, so enter the same twice for a fixed
    one. The types are listed [below](#powers).
- The number at the end works [as for items](#the-number-at-the-end). The numbers of uniques are separate from them.

The same can be done with a file that has the columns of `unique_itemdat.tsv`, and `addUniqueItemDataFromTsv`. There,
`uniqueBaseItem` is a name, such as `SPIKCLUB` for the uniques of clubs. An empty `cursorGraphic` looks like the normal
item. A name that the game doesn't know can be used too, if an item you added from a table has it.

!!! warning "No more than 128"
    DevilutionX has room for 128 unique items. Diablo has 90 and Hellfire 110, so all mods together can add 38, or 18 in
    Hellfire. It doesn't check this, so more of them can crash the game.

Uniques are rare: about 2 in 100 magic items, and 16 in 100 from a unique monster. In single player, each of them drops
only once per game.

## Prefixes and suffixes

The names and powers of magic items are in `items/item_prefixes.tsv` ("Bronze") and `items/item_suffixes.tsv` ("of the
fox"). They can't be added from Lua, so copy the table into your mod and change it there.

| Column | Value |
| --- | --- |
| `name` | For a suffix without "of" |
| `power`, `power.value1`, `power.value2` | The [power](#powers), and its least and highest value |
| `minLevel` | The level of the item, explained below |
| `itemTypes` | Where it can be: `Weapon` (swords, axes and maces), `Bow`, `Staff`, `Armor` (also helmets), `Shield`, `Misc` (rings and amulets) |
| `alignment` | `Good`, `Evil` or `Any`. Good and evil are never on the same item |
| `chance` | How often it is picked: 2 is twice as often as 1 |
| `useful` | `false` for the bad ones. Shops and chests with good items leave them out |
| `minVal`, `maxVal` | What it adds to the price, for the least and the highest value |
| `multVal` | What the price of the item is multiplied with. Negative divides it |

The level of an item is that of the monster that dropped it, or twice the dungeon level for chests and the floor. Only
those with a `minLevel` between half of it and the level itself can be picked. So weak ones stop turning up deeper
down. The half is at most 25.

Add new rows at the end. A saved item in multiplayer is made again from its random seed when it is loaded, so changes to
these tables, and to the rows of items, can turn the items of existing heroes into others. Start a new hero after a
change.

Keep the `chance` of all rows that fit one kind of item under 256 together. Bows have the most: 78 for prefixes in
Diablo.

## Powers

The same powers are used for uniques, prefixes and suffixes. This is the name in the tables, and the one of
`items.ItemEffectType`:

| Table | Lua | Effect |
| --- | --- | --- |
| `TOHIT` | `ToHit` | Chance to hit |
| `DAMP` | `DamagePercent` | Damage in percent |
| `TOHIT_DAMP` | `ToHitDamagePercent` | Both, see below |
| `DAMMOD` | `DamageModifier` | Damage in points |
| `ACP` | `ArmorClassPercent` | Armor in percent |
| `STR`, `MAG`, `DEX`, `VIT` | `Strength`, `Magic`, `Dexterity`, `Vitality` | An attribute |
| `ATTRIBS` | `Attributes` | All four |
| `LIFE`, `MANA` | `Life`, `Mana` | Life or mana in points |
| `FIRERES`, `LIGHTRES`, `MAGICRES`, `ALLRES` | `FireResist`, `LightningResist`, `MagicResist`, `AllResist` | Resistances in percent |
| `GETHIT` | `GetHit` | Less damage from each hit |
| `FIREDAM`, `LIGHTDAM` | `FireDamage`, `LightningDamage` | Added damage of melee weapons |
| `FIRE_ARROWS`, `LIGHT_ARROWS` | `FireArrows`, `LightningArrows` | The same for bows |
| `SPLLVLADD` | `SpellLevelAdd` | Levels of all spells |
| `STEALLIFE`, `STEALMANA` | `StealLife`, `StealMana` | 3 or 5 percent |
| `FASTATTACK`, `FASTRECOVER`, `FASTBLOCK` | `FastAttack`, `FastRecover`, `FastBlock` | Faster, in steps from 1 |
| `TARGAC` | `TargetArmorClass` | Damages the armor of the target |
| `LIGHT` | `Light` | Light radius |
| `DUR`, `INDESTRUCTIBLE` | `Durability`, `Indestructible` | Durability in percent |
| `THORNS`, `KNOCKBACK` | `Thorns`, `Knockback` | Attackers take damage; hits push back |

Most have a bad version that takes away instead, with `_CURSE` or `Curse` at the end. Enter positive values for it.

`TOHIT_DAMP` gets its chance to hit from the first value, and only knows the ones in the table of the game: 20, 36, 51,
66, 81, 96, 111, 126 and 151, and 25 and 50 for the curse. With another one, the game stops with an error. Use `TOHIT`
and `DAMP` together instead.

## Trying it

In a [debug build](../debug-mode/testing-with-the-console.md), these drop one next to you:

```lua
dev.items.spawn("Ironwood Club")
dev.items.spawnUnique("Splinterbane")
```

`spawn` makes random items until the name fits, so the club can be a magic one, and it can take a moment. If it doesn't
find the item, check `dropRate` and `minMonsterLevel`.
