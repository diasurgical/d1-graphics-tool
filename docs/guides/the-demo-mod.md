# The Demo Mod

The Crash-Test Cathedral is a small mod with an example of nearly everything in the guides. Play it to see what is
possible, take it apart to see how it is done, or use it as the start of your own. This guide goes through the mod from
start to finish, up to sharing it.

!!! note "DevilutionX 1.6"
    The mod needs DevilutionX's development version, which will be released as 1.6.

![The main menu of the mod](../assets/images/demo-mod/menu.png)

## Playing it

1. Download `crashtest.mpq` from the [releases page](https://github.com/diasurgical/d1-modding-kit/releases).
2. Put it in the [`mods` folder](../getting-started/mod-setup.md#putting-the-mod-in-devilutionx) of DevilutionX.
3. Turn it on in Settings > Mods.

You also need `DIABDAT.MPQ`. The mod has heroes of its own, yours are back when you turn it off.

To take it apart, [open the MPQ](../getting-started/opening-mpq.md): it has all the files of the mod. What they are made
from is in [`demo-mod`](https://github.com/diasurgical/d1-modding-kit/tree/master/demo-mod) in the repository.

## What is in it

Dummies have taken over the cathedral. Ogden has a Workshop where they are built, and wants to know how much they can
take.

![The hero among dummies on level 1](../assets/images/demo-mod/dummies.png)

| Part | Look at | Guide |
| --- | --- | --- |
| The dummy, 12 kinds of it and 12 with a name | `monsters`, `dummies.lua`, `txtdata/monsters` | [Rendering a Monster](3d-rendering/rendering-a-monster.md), [Monsters](data/monsters.md), [TRN Files](palettes/trn-files.md) |
| Their sounds | `monsters/mannequin/*.wav` | [Sounds for a Monster](sound/monster-sounds.md) |
| 14 clubs and 7 unique ones | `clubs.lua`, `data/inv`, `items` | [Items](data/items.md), [Rendering an Item](3d-rendering/rendering-an-item.md) |
| "Splintering" and "of the crash", powers for magic items | `txtdata/items` | [Items](data/items.md#prefixes-and-suffixes) |
| Static Shock, a cheaper Charged Bolt | `txtdata/spells` | [Classes and Spells](data/classes-and-spells.md#spells) |
| The Templar and the Inspector | `heroes.lua`, `txtdata/classes`, `plrgfx` | [Classes and Spells](data/classes-and-spells.md) |
| The cathedral | `levels/l1data`, `objects` | [Rendering a Tileset](3d-rendering/rendering-a-tileset.md) |
| Its colors: sand, blue, green or red | `levels/l1data/l1_1.pal` to `l1_4.pal` | [The Palette](palettes/the-palette.md) |
| The Poisoned Water Supply, a new map | `levels/l3data` | [Creating a Map](levels/creating-a-map.md), [Using a Map](levels/using-a-map.md) |
| An arena, with `/arena 1` in multiplayer | `arena` | [Using a Map](levels/using-a-map.md) |
| The Workshop, a town of its own | `workshop.lua`, `levels/workshop` | [Creating a Town](lua/creating-a-town.md) |
| The dummies in Tristram, and Griswold by the well | `towners`, `txtdata/towners` | [Replacing a Towner's Sprite](npcs/replacing-a-towner-sprite.md), [Moving a Towner](npcs/moving-a-towner.md) |
| Work from Ogden and Pepin | `tasks.lua` | [Creating a Task](lua/creating-a-task.md) |
| A gift from Gillian, mana from Cain, "Crash!" | `extras.lua` | [Dialog Options](lua/towner-dialog-option.md), [Game Events](lua/reacting-to-events.md) |
| The Fallen Star | `txtdata/quests`, `txtdata/objects` | [Quests](data/quests.md) |
| German and Danish | `texts.lua`, `txtdata/monsters` | [Translating a Mod](lua/translating-a-mod.md) |
| Menu, logo and font | `ui_art`, `fonts`, `data` | [Creating a Main Menu](fonts/creating-a-menu.md), [Importing a Font](fonts/importing-a-font.md) |
| Load screens, music and intro | `gendata`, `music` | [Load Screens](3d-rendering/rendering-a-load-screen.md), [Music](sound/music.md), [Intro](videos/replacing-the-intro.md) |

![The hero in the Workshop, with three of the towners](../assets/images/demo-mod/workshop.png)

The scripts are in `lua/mods/crashtest`. `init.lua` only loads the others, so each part has a file of its own that you can
copy to your mod, or leave out with `--` in front of its line.

## Leaving out what you don't replace

A mod with new monsters still has those of the game. Rows can't be taken out of the tables, as the game looks them up by
their position. The demo mod turns them off instead:

| What | How |
| --- | --- |
| Monsters | `availability` is `Never` in `monstdat.tsv`. Maps of the game still place them, so they look like dummies and have their names |
| Weapons and armor | `dropRate` is `0` in `itemdat.tsv`. [Every kind needs one item](data/items.md) that can still drop, and one for each base of a unique quest reward has to stay in the table |
| Classes | [`Hellfire` as availability](data/classes-and-spells.md), and two new ones in their place |
| Quests | [A level that doesn't exist](data/quests.md#leaving-out-a-quest), for those that start in the dungeon |
| Towners | The cows and the wounded townsman are taken out of `towners.tsv` |

The catacombs, the caves and hell still have the look of the game, as do Tristram and the heroes. A mod doesn't have to
replace everything.

## Things that came up

Some parts only showed a problem when they came together:

- **The brightness of a tileset.** The game darkens a color by moving it down its ramp of 16. When a wall uses colors from
    several ramps, some pixels turn black before others. The cathedral uses one ramp for each material, and each starts at
    the brightest color that is really used.
- **Rock that hides the hero.** The rock in front of a room has to fade like any other wall. Its subtiles need the flag
    [Transparent](tilesets/tileset-properties.md#see-through-walls), and in a map of your own, the
    [room](levels/rooms.md#where-a-room-starts-and-ends) has to reach over the whole tile.
- **The last picture at the edge of the map.** The rock of the game mostly has no floor, as more rock in front covers it.
    Around the map of the Poisoned Water Supply the game puts other tiles, and what was on the screen before showed
    through. So the rock of the mod has a black floor.
- **A quest that didn't end with the last monster in sight.** A skeleton was still hiding in a barrel of the [Poisoned
    Water Supply](levels/using-a-map.md#the-poisoned-water-supply).
- **Objects of a moved quest.** They are loaded by [level](data/quests.md#moving-a-quest) as well.

![The new map of the Poisoned Water Supply](../assets/images/demo-mod/water.png)

So test a mod as a whole, not just its parts. Keep the log of the game in view: start DevilutionX from a terminal and
look for `ERROR` and `CRITICAL`. With a [debug build](debug-mode/testing-with-the-console.md) you can go straight to every
level and quest.

## The manifest

`manifest.ini` is what players see in Settings > Mods, and it keeps the save games apart:

```ini
[mod]
name=The Crash-Test Cathedral
description=The demo mod of the Diablo Modding Kit: dummies, clubs, a town, maps, music and everything else its guides teach.
author=Diasurgical
version=1.0
homepage=https://diasurgical.github.io/d1-modding-kit/
license=See README.md of the source files
saveExtension=ctc
programId=CTCA
```

Pick a `saveExtension` and a `programId` that no other mod uses, before the first release. They only apply to a packed
mod.

## New versions

Heroes and games are saved with numbers, not names. A new version can change how something looks and what it can do, but
what is released keeps its number:

| What | Its number | In the demo mod |
| --- | --- | --- |
| Items | The one after the list in `addItemData`, counted up | Clubs from 52000, the items of the tasks from 52200 |
| Unique items | The one after the list in `addUniqueItemData` | From 52000 |
| Classes | The order they are loaded in | Templar, Inspector |
| Monsters | The order of the rows | Their kills are counted by it |
| Towns | `townId` | 52 |
| The save games | `saveExtension` | `ctc` |

So add new things at the end, and leave gaps between lists that can grow. To take an item out, set its `dropRate` to `0`
instead of removing it. If that isn't possible, use a new `saveExtension`: the players start over, but nothing breaks.

Quests and the levels of a game that is already started don't change until a new game. Raise `version` with every release,
so players can tell you which one they have. In multiplayer, everyone needs the same version.

## Sharing it

1. Go through the folder. Take out test files, and everything that comes from the game: players have it already, and you
    can't share it. Also check the license of what you got from others, and list it where players can find it.
2. Pack it with Tools > Pack Mod to MPQ..., or on the command line:

    ```sh
    D1GraphicsTool pack crashtest
    ```

3. Test the MPQ, not the folder. Take the folder out of `mods` first. A packed mod has its own heroes, so this is also how
    the mod is for a new player.
4. Share the `.mpq`, and tell players where to put it and which version of DevilutionX it needs. The file has to keep its
    name, as it is also the name of the folder in `lua/mods`.

The README of the [sources](https://github.com/diasurgical/d1-modding-kit/tree/master/demo-mod) shows how a mod can be
built from its sources with one command, and lists the credits.
