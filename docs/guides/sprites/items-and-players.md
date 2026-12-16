# Items and Player Graphics

An item has up to three graphics: its icon in the inventory, the animation of it dropping to the ground, and the hero
carrying it. This guide shows which file holds what, and how to replace it.

Everything here uses the [shared colors](../palettes/the-palette.md#the-built-in-palette). Select `_default.pal` in the
Palette panel before you add or replace frames, and see [Editing a Sprite](editing-a-sprite.md) for the commands.
To make an item from a 3D model, see [Rendering an Item or Object](../3d-rendering/rendering-an-item.md).

!!! note "DevilutionX 1.6"
    The tables mentioned below are the ones of DevilutionX's development version, which will be released as 1.6. In the
    original Diablo and Hellfire they are part of the program.

## Item icons

`data/inv/objcurs.cel` holds the mouse cursors and the icons of all items. The icon is also the cursor while you carry
the item around.

![Six frames of objcurs.cel with their numbers: the hand, a potion, a dagger, a sword, a helmet and an armor](../../assets/images/sprites/objcurs-icons.png)

Frames 1 to 11 are the hand, the cursors of spells and skills, and the hourglass. The items follow from 12. Hellfire
adds 61 more in `objcurs2.cel`.

### Replacing an icon

1. Open `data/inv/objcurs.cel` with File > Open from MPQ, select `_default.pal`, and go to the frame of the item. The
    short sword is frame 76.

    ![The short sword in objcurs.cel](../../assets/images/sprites/objcurs.png#only-light)
    ![The short sword in objcurs.cel](../../assets/images/sprites/objcurs-dark.png#only-dark)

2. Draw the new icon on a transparent background, in the size of the old one.
3. Choose Edit > Frame > Replace and select it.
4. Save the file as `mymod/data/inv/objcurs.cel`.

Don't insert, append or delete frames. The game finds an icon by its number, and Hellfire's icons continue where
`objcurs.cel` ends.

Items share icons: every short sword in the game uses frame 76, including magic ones. About half of the unique items have their own.

### The size of an icon

The size of the icon is the space the item takes in the inventory, at 28 pixels per slot:

| Size | Slots | Such as |
| --- | --- | --- |
| 28×28 | 1×1 | Potions, rings |
| 28×56 | 1×2 | Daggers |
| 28×84 | 1×3 | Swords, clubs |
| 56×56 | 2×2 | Helmets, books |
| 56×84 | 2×3 | Armor, bows, axes |

To change how many slots an item takes, give its icon another of these sizes. DevilutionX keeps the widths of the
frames in a text file, one per line in the order of the frames. Copy
[`objcurs-widths.txt`](https://github.com/diasurgical/DevilutionX/blob/master/assets/data/inv/objcurs-widths.txt) to
`mymod/data/inv/` and change the line with the number of the frame. The height is read from the frame.

### Giving an item another icon

In `txtdata/items/itemdat.tsv`, `cursorGraphic` is the icon of an item, by name: `SHORT_SWORD`, `GREAT_AXE`. In
`unique_itemdat.tsv`, an empty one means the item looks like its base item. Copy the table to the same path in your mod
and enter the name another item uses. New names can't be added to the table, but a new item can get [an icon of its
own](../data/items.md#adding-an-item) from Lua.

## Items on the ground

When an item drops, the game plays an animation from the `items` folder once. The last frame stays on the ground.

![Every other frame of swrdflip.cel: the sword flies up, turns over and lands](../../assets/images/sprites/item-drop.png)

There is one file per kind of item, not per item:

| File | Items |
| --- | --- |
| `swrdflip` | Swords and daggers |
| `mace` | Maces, clubs, hammers and flails |
| `axe` | Axes |
| `cleaver` | The Butcher's Cleaver |
| `bow` | Bows |
| `staff` | Staves |
| `wshield` | Buckler, small shield and Split Skull Shield |
| `shield` | The other shields |
| `helmut` | Helmets |
| `crownf` | Crowns |
| `larmor` | Light armor: leather, rags, robes and capes |
| `armor2` | Mail |
| `fplatear` | Plate |
| `ring` | Rings and amulets |
| `scroll`, `fbook` | Scrolls, books |
| `goldflip` | Gold |
| `fbttle`, `fbttlebb`, `fbttledb` and so on | Potions, elixirs and oils, one file per color |

The rest are quest items, such as `rock` for the Magic Rock and `fmush` for the mushroom. The file follows from the
icon, so an item with another `cursorGraphic` also drops differently.

The width and the number of frames are part of the game. Keep the frames 96 pixels wide and don't add or remove any.
To change only how the item looks when it lies there, replace the last frame. The magic rock is the exception: it
keeps glowing, with frames 1 to 10 on the ground and 11 to 20 on its stand.

## Heroes

Heroes are drawn with their equipment, so `plrgfx` has a separate file for every combination of class, armor, weapon
and animation. That makes 255 files for each class of Diablo.

### The file names

`plrgfx/warrior/wls/wlsat.cl2` is the warrior (`w`) in light armor (`l`) with a sword (`s`), attacking (`at`). The
folder is named after the first three letters.

**1. Class**

| Letter | Class | Folder in `plrgfx` |
| --- | --- | --- |
| `w` | Warrior, also used for the barbarian | `warrior` |
| `r` | Rogue, also used for the bard | `rogue` |
| `s` | Sorcerer | `sorceror` (with an `o`) |
| `m` | Monk (Hellfire) | `monk` |

**2. Armor**

| Letter | Armor |
| --- | --- |
| `l` | None or light: leather, rags, robes and capes |
| `m` | Medium: mail |
| `h` | Heavy: plate |

![The warrior without a weapon in light, medium and heavy armor](../../assets/images/sprites/player-armor.png)

**3. Weapon**

| Letter | In hand | Letter | In hand |
| --- | --- | --- | --- |
| `n` | Nothing | `b` | Bow |
| `u` | Shield | `a` | Axe |
| `s` | Sword or dagger | `m` | Mace or club |
| `d` | Sword and shield | `h` | Mace and shield |
| | | `t` | Staff |

![The warrior in light armor with each weapon](../../assets/images/sprites/player-weapons.png)

Helmets don't show, and all swords look the same. Magic and unique items have no look of their own either.

**4. Animation**

| Letters | Animation | |
| --- | --- | --- |
| `st` | Standing in town | |
| `wl` | Walking in town | |
| `as` | Standing in the dungeon | |
| `aw` | Walking in the dungeon | |
| `at` | Attack | |
| `ht` | Getting hit | |
| `bl` | Block | Only with a shield (`u`, `d`, `h`). The monk also blocks without one |
| `fm` | Casting a fire spell | |
| `lm` | Casting a lightning spell | |
| `qm` | Casting any other spell | |
| `dt` | Death | Only without a weapon (`n`), and used for all of them |

Each file has 8 groups, one per [direction](creating-a-sprite.md#directions).

### Recoloring a hero

To change colors only, you don't have to touch the sprites. DevilutionX applies these [TRN
files](../palettes/trn-files.md) when it loads them, if your mod has them:

| File | Applies to |
| --- | --- |
| `plrgfx/warrior.trn` | Everything the warrior wears. Likewise `rogue`, `sorcerer` (with an `e`), `monk`, `bard` and `barbarian` |
| `plrgfx/warrior/whs/whsat.trn` | Only the CL2 of the same name |

`barbarian.trn` and `bard.trn` are the way to tell these two apart from the warrior and the rogue.

### Changing a set of files

A new look for one armor means editing all of its weapon folders: 85 files. The [command
line](../../reference/command-line.md) converts them in one go. This exports the warrior's heavy armor with a sword from
the extracted `DIABDAT.MPQ`, one folder of frames per file:

```sh
for f in diabdat/plrgfx/warrior/whs/*.cl2; do
  D1GraphicsTool convert "$f" "edit/$(basename "$f" .cl2)/"
done
```

Edit the frames, keeping their size and names. Then build the files in your mod:

```sh
for d in edit/*/; do
  n=$(basename "$d")                # whsat
  D1GraphicsTool convert "$d" "mymod/plrgfx/warrior/${n%??}/$n.cl2" --groups 8
done
```

With `wh?` in place of `whs`, the first loop takes every weapon.

A combination you leave out keeps the look of the original, and the hero changes back when they equip it. In town, the
hero uses `st` and `wl`, so include those.

### Size and length

Each class has its tables in `txtdata/classes`, e.g. `txtdata/classes/warrior`. To change them, copy the file to the same
path in your mod. Keep the rows in order.

`sprites.tsv` has the width of the frames, for all armors and weapons together:

| Row | Files | Warrior | Rogue | Sorcerer | Monk |
| --- | --- | --- | --- | --- | --- |
| `stand` | `st`, `as` | 96 | 96 | 96 | 112 |
| `walk` | `wl`, `aw` | 96 | 96 | 96 | 112 |
| `attack` | `at`, except with a bow | 128 | 128 | 128 | 130 |
| `bow` | `at` with a bow | 96 | 128 | 128 | 130 |
| `swHit` | `ht` | 96 | 96 | 96 | 98 |
| `block` | `bl` | 96 | 96 | 96 | 98 |
| `lightning`, `fire`, `magic` | `lm`, `fm`, `qm` | 96 | 96 | 128 | 114 |
| `death` | `dt` | 128 | 128 | 128 | 160 |

`animations.tsv` has the number of frames per direction:

| Row | Files |
| --- | --- |
| `townIdleFrames`, `townWalkingFrames` | `st`, `wl` |
| `idleFrames`, `walkingFrames` | `as`, `aw` |
| `swordFrames`, `swordShieldFrames`, `bowFrames` and so on | `at` with that weapon |
| `swordActionFrame` and so on | The frame of the attack that hits |
| `castingFrames`, `castingActionFrame` | `fm`, `lm` and `qm`, and the frame that casts the spell |
| `recoveryFrames`, `blockingFrames`, `deathFrames` | `ht`, `bl`, `dt` |

More frames make the action slower: attacks, spells and steps show a new frame every game tick. So longer attacks change
the balance of the game, not only its looks.

Two lengths of the warrior and the barbarian are part of the program: 8 frames for standing in the dungeon with a bow,
and 15 for dying in medium or heavy armor.

## Trying it

Enable the mod and start a game. In a [debug build](../debug-mode/debug-build.md), these drop an item at your feet and
raise your attributes to the maximum of your class:

```lua
dev.items.spawn("Short Sword")
dev.player.stats.setAttrToMax()
```

Equipment you don't meet the requirements for is drawn in red in the inventory, and doesn't show on the hero.
