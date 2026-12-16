# What a Mod Can and Can't Change

!!! note "DevilutionX 1.6"
    This page is about DevilutionX's development version, which will be released as 1.6. Older versions have fewer data
    tables and Lua functions.

A mod can give Diablo a new look, new monsters, items, classes and towns, and another balance. The rules of the game,
such as how levels are built and how quests play out, are part of DevilutionX itself. Read this before you plan a large
mod, so you don't build it around something that can't be done yet.

There are three ways to change the game:

- **Files.** A graphic, sound, map or palette in your mod is used instead of the game's file with the same path.
- **Data tables.** The TSV files in `txtdata` hold the numbers and names of monsters, items, spells and more. They are
    replaced like any other file. See [Data Tables](../reference/data-tables.md).
- **Lua scripts.** A script adds to the tables, adds towns and dialog options, and reacts to what happens in the game.
    See [First Steps with Lua](../guides/lua/first-steps.md).

What none of them can do needs a change to the source code of DevilutionX. A mod can't include such a change: you would
have to release your own version of the game.

## At a glance

| | Change what is there | Add new ones |
| --- | --- | --- |
| [Graphics, palettes and fonts](#graphics-and-interface) | Yes | For what you can add below |
| [Sounds and music](#sounds-music-and-videos) | Yes | Only in the place of a sound the game doesn't use |
| [Monsters](#monsters) | Yes | Yes, with the behavior of an existing one |
| [Items](#items) | Yes | Yes, with the existing effects |
| [Classes](#classes) | Yes | Yes, with the existing abilities |
| [Spells and missiles](#spells-and-missiles) | Partly | No |
| [Objects and shrines](#objects-and-shrines) | Partly | No |
| [Towns and towners](#towns-and-towners) | Yes | Yes, with the existing roles |
| [Dungeon levels](#levels) | Tilesets and fixed maps | No |
| [Speeches](#quests-and-speeches) | Yes | Yes |
| [Quests](#quests-and-speeches) | Partly | No, but a script can make a small task |

## Graphics and interface

You can replace every graphic: [sprites](../guides/sprites/creating-a-sprite.md),
[tilesets](../guides/tilesets/creating-a-tileset.md), [palettes](../guides/palettes/the-palette.md),
[fonts](../guides/fonts/importing-a-font.md), [load screens](../guides/fonts/creating-a-load-screen.md), the
[menus](../guides/fonts/creating-a-menu.md) and the control panel. The size and number of frames can change
where a data table has them, as for monsters.

You can't:

- Move or add buttons and windows. The layout of the interface is fixed, so new art has to fit it.
- Draw pictures from a script. Scripts can only draw text.
- Use more than 256 colors at a time, or change which colors [cycle](../guides/palettes/color-cycling.md).

## Sounds, music and videos

You can replace every sound and voice line, and the [music](../guides/sound/music.md). There is one track for each kind
of level, one for the town and one for the menu. New [monsters](../guides/sound/monster-sounds.md) and items can have
sounds of their own.

You can't:

- Add to the list of sounds in `sound/effects.tsv`. It does have sounds the game never plays, such as `Tremain0`, the
    voice of a priest who was cut from the game. Give such a row the path of your own file, and you have a new sound.
- Give a single level its own music.

The [videos](../guides/videos/replacing-the-intro.md), such as the intro and the ending, can be replaced as well. They are
in the Smacker format (`.smk`), which the tool can make from [a video or rendered
frames](../reference/command-line.md#videos).

## Monsters

You can change everything in `monsters/monstdat.tsv`: the sprite, hit points, damage, resistances, experience and the
dungeon levels a monster appears on. A script can add new monsters, up to 62 of them, and unique monsters. See
[Monsters](../guides/data/monsters.md).

You can't:

- Write new behavior. Each monster uses one of the game's, picked in the `ai` column: a new monster can act like a
    zombie or like a succubus, but not in a way of its own.
- Choose what it drops. A monster drops random items or nothing, apart from the two unique items the game has for this:
    the Butcher's cleaver and the Skeleton King's crown.
- Place a monster from a script. Monsters come from their dungeon levels in the table, or from a
    [map](../guides/levels/editing-dun-files.md). A map can only have the monsters of the game, not new ones.

## Items

You can change all items, unique items, prefixes and suffixes. A script can add new items and unique items, with their
own [icon, drop animation](../guides/3d-rendering/rendering-an-item.md) and sounds. See
[Items](../guides/data/items.md).

You can't:

- Make new powers. Unique items, prefixes and suffixes are made from the list the game has, such as added strength or
    fire damage.
- Make new kinds of equipment, or new places to wear it.
- Change how the shops pick what they sell.

A script can decide what happens when an item is [used from the inventory or
belt](../guides/lua/reacting-to-events.md#no-elixirs-in-town), within what the [Lua API](../reference/lua-api.md) can do.

## Classes

You can change the starting stats, growth, starting items, animations and voice of each class, and the experience needed
for each level. A script can add new classes. See [Classes and Spells](../guides/data/classes-and-spells.md).

You can't make new abilities. A class can have the ones of the game: critical strikes, two weapons, iron skin, natural
resistance and sensing traps. Its skill is one of the existing spells.

## Spells and missiles

You can change the [name, mana cost, price and requirements](../guides/data/classes-and-spells.md#spells) of a spell,
and which missiles it casts. Missiles can have other graphics and sounds.

You can't:

- Add a spell. You can turn one you don't need into something else, made from the existing missiles.
- Change how a missile moves, or the formulas for its damage.

## Objects and shrines

You can change how objects look and on which levels they appear. Shrines can have other names, messages and strengths.

You can't add new objects or shrines, or change what happens when they are used beyond picking another of the game's
shrine effects.

## Towns and towners

You can [move](../guides/npcs/moving-a-towner.md), rename and [redraw](../guides/npcs/replacing-a-towner-sprite.md) the
towners, change what they say and [add options](../guides/lua/towner-dialog-option.md) to their menus. A script can
[add whole towns](../guides/lua/creating-a-town.md), with their own map, tileset, palette and load screen.

You can't make a towner with a new role. Everyone in town is one of the game's towners underneath, such as a smith or a
healer, with that towner's shop or talk.

## Levels

You can replace the tileset and palettes of each kind of level, and the [fixed maps](../guides/levels/editing-dun-files.md)
of the quests, with their monsters and objects.

You can't:

- Change how the random levels are laid out. The game picks megatiles by their number, so a new tileset has to [keep
    them in place](../guides/tilesets/editing-a-tileset.md#keep-the-numbers-in-place).
- Add dungeon levels, or change which are cathedral, catacombs, caves or hell.
- Add a map of your own to the dungeon, or a way into one. It can only [take the place of a map of the
    game](../guides/levels/using-a-map.md#giving-it-a-place-in-the-game), such as a quest level or an arena. Only towns can
    be added, and they have no monsters.
- Move the stairs and the starting point of most quest maps. They are at fixed places, so keep those parts of the map
    where they are.

## Quests and speeches

You can [change](../guides/data/quests.md) the name of a quest, everything that is said about it, and the level it is on.
Keep it on the same kind of level, as its rooms are made for that. You can also add speeches of your own, for a towner's gossip or about one of the
quests.

You can't:

- Add a quest to the quest log.
- Change how a quest plays out. The game decides who starts it, what has to be done and what the reward is.
- Open a speech from a script. It can show a [line of text](../guides/lua/first-steps.md#hello-tristram) instead.

A script can make [a small task](../guides/lua/creating-a-task.md): an option in a towner's menu that asks for an item or a number of killed monsters, and
gives a reward.

## Scripts

Apart from the limits above, keep these in mind:

- **Nothing is saved.** A script can't store anything in the saved game. Work out where the player is from what the game
    does save: the items they carry, their level, the monsters they killed and the finished quests.
- **Only some events.** A script is told when a monster takes damage, but not when it dies, and not when the player
    enters a level. [Events](../guides/lua/first-steps.md#events) lists them all.
- **Multiplayer.** Every player needs the mod, [packed into an MPQ](mod-setup.md#save-games-and-multiplayer). Most of
    what a script does happens only on the computer it runs on.

## Changing the data tables

DevilutionX keeps its tables in [assets/txtdata](https://github.com/diasurgical/devilutionX/tree/master/assets/txtdata),
and the ones of Hellfire in [mods/hf/txtdata](https://github.com/diasurgical/devilutionX/tree/master/mods/hf/txtdata).
Copy a table into your mod under the same path and change the copy. [Data Tables](../reference/data-tables.md) lists
them all and explains their columns.

- **Keep the rows in order.** Most tables are read by the position of the row, and the name in the first column is
    ignored. A row that is moved, added or removed shifts all the ones below it. [A few
    tables](../reference/data-tables.md#the-order-of-the-rows) go by the name.
- **Add with a script where you can.** Monsters, unique monsters, items, unique items and classes can be added with
    [Lua](../reference/lua-api.md). Your mod then works together with others that do the same.
- **New texts are in one language.** The game has no translations for them. Only texts from a script can be
    [translated](../guides/lua/translating-a-mod.md).
- **One table, one mod.** A table is always replaced as a whole. If two mods replace the same one, the changes of only
    one of them are used. This is also true for Hellfire, which is a mod itself: for a mod that is played with it, start
    from Hellfire's table if it has one.

## Missing something?

This list gets shorter as DevilutionX opens up more of the game to mods. If your mod needs something that isn't possible
yet, tell us on the [Diasurgical Discord](https://discord.gg/devilutionx) what you want to make. It helps to decide what
to work on next.
