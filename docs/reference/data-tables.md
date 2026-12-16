# Data Tables

DevilutionX keeps the numbers, names and texts of the game in tables: the files in `txtdata`. This page lists them all,
and what is in their columns.

!!! note "Not the game data of the tool"
    [Game Data](game-data.md) is about a JSON file that this tool reads, to show graphics with the right palette. The
    tables on this page are read by the game, and change how it plays. A mod with new graphics can need both.

!!! note "DevilutionX 1.6"
    The tables are the ones of DevilutionX's development version, which will be released as 1.6. Older versions have
    fewer of them, with other columns.

## Changing a table

1. Get the original from [assets/txtdata](https://github.com/diasurgical/devilutionX/tree/master/assets/txtdata), or
    from [mods/hf/txtdata](https://github.com/diasurgical/devilutionX/tree/master/mods/hf/txtdata) for a mod that is
    played with Hellfire, if it has the table.
2. Save it in your mod under the same path, e.g. `mymod/txtdata/items/itemdat.tsv`.
3. Change the values, enable the mod and start the game.

Your table replaces the whole original. If you only want to add something, look at the last column below: what can be
added from [Lua](../guides/lua/first-steps.md) doesn't need a copy of the table, and works together with other mods.

A table is a text file with a row per line and a tab between the columns. Use a text editor that doesn't turn tabs into
spaces. A spreadsheet program is easier to read, but check that it saves as tab-separated text and didn't change values
on the way: some turn `1-5` into a date, or put quotes around texts.

- The first line has the names of the columns and is skipped. The game goes by the order of the columns, so don't move
    them.
- An empty value still needs its tabs.
- Values in a list are separated by commas, without spaces: `Fire,Targeted`.
- Paths are written with `\`, and mostly without the extension.
- Names such as `SHORT_SWORD` or `RESIST_FIRE` come from a fixed list in the game. The ones used in the original table
    show what there is.

If the game can't read a value, it stops with a message that names the file, the row and the column.

### The order of the rows

In most tables a row is known by its position, and the first column is only there for you to read. Moving or removing
a row then changes all the ones below it. These are the exceptions:

| Table | A row is known by |
| --- | --- |
| `monsters/monstdat.tsv` | Its id, `_monster_id` |
| `text/textdat.tsv` | Its id. Rows with a new id are added |
| `towners/towners.tsv`, `towners/quest_dialog.tsv` | The towner in the first column |
| `Experience.tsv` | The level |

The files of a class look like they go by name too, but they are read by position.

## All tables

| Table | One row per | Add from Lua |
| --- | --- | --- |
| [`Experience.tsv`](#experience) | Character level | |
| [`classes/classdat.tsv`](#classes) and a folder per class | Class | Yes |
| [`items/itemdat.tsv`](#items) | Item | Yes |
| [`items/unique_itemdat.tsv`](#items) | Unique item | Yes |
| [`items/item_prefixes.tsv`, `items/item_suffixes.tsv`](#items) | Prefix or suffix of magic items | |
| [`missiles/misdat.tsv`](#missiles) | Missile | |
| [`missiles/missile_sprites.tsv`](#missiles) | Graphic of missiles | |
| [`monsters/monstdat.tsv`](#monsters) | Monster | Yes |
| [`monsters/unique_monstdat.tsv`](#monsters) | Unique monster | Yes |
| [`objects/objdat.tsv`](#objects) | Object in the dungeon | |
| [`quests/questdat.tsv`](#quests) | Quest | |
| [`shrines/shrines.tsv`](#shrines) | Shrine | |
| [`sound/effects.tsv`](#sounds) | Sound | |
| [`spells/spelldat.tsv`](#spells) | Spell | |
| [`text/textdat.tsv`](#texts) | Speech | |
| [`towners/towners.tsv`](#towners) | Towner | |
| [`towners/quest_dialog.tsv`](#towners) | Towner, with a speech per quest | |

`sound/effects-unused.tsv` and `text/textdat-unused.tsv` are lists of what the original game has but never uses. They
aren't read.

Hellfire has its own version of all of these except `Experience.tsv`, `items/itemdat.tsv`,
`monsters/unique_monstdat.tsv`, `objects/objdat.tsv`, `quests/questdat.tsv` and `text/textdat.tsv`. Of the classes, it
has its own list, and the starting items and attributes of the sorcerer.

## Experience

`Level` and the `Experience` it takes to get past it. The last row is the highest level. See [Classes and
Spells](../guides/data/classes-and-spells.md#experience).

## Classes

`classes/classdat.tsv` lists the classes: `className`, the folder with the other files (`folderName`), the `portrait` in
the menu and the background of the inventory (`inv`). Each folder has:

| File | Holds |
| --- | --- |
| `attributes.tsv` | Attributes at the start and at most, life, mana and abilities |
| `starting_loadout.tsv` | Skill, spell, items and gold of a new hero |
| `sprites.tsv`, `animations.tsv` | [The size and length of the animations](../guides/sprites/items-and-players.md#size-and-length) |
| `sounds.tsv` | The sound for everything the hero says |

See [Classes and Spells](../guides/data/classes-and-spells.md).

## Items

All columns are explained in [Items](../guides/data/items.md):
[`itemdat.tsv`](../guides/data/items.md#the-values-of-an-item),
[`unique_itemdat.tsv`](../guides/data/items.md#unique-items), and the [prefixes and
suffixes](../guides/data/items.md#prefixes-and-suffixes).

## Missiles

A missile is everything a spell or shot puts into the world: arrows, fire balls, but also the healing of the player. In
`missiles/misdat.tsv`:

| Column | Value |
| --- | --- |
| `id` | Only for reading |
| `addFn`, `processFn` | What it does when it starts and as it moves. These are functions of the game |
| `castSound`, `hitSound` | Ids from `sound/effects.tsv`, or empty |
| `graphic` | An id from `missile_sprites.tsv` |
| `flags` | The kind of damage, which the resistances go by: `Physical`, `Fire`, `Lightning`, `Magic` or `Acid`. Also `Arrow` for shots, and `Invisible` |
| `movementDistribution` | `Blockable` stops at what it hits, `Unblockable` goes on. Empty for missiles that don't move |

For `missile_sprites.tsv`, see [Creating a Sprite](../guides/sprites/creating-a-sprite.md#missiles).

## Monsters

All columns are explained in [Monsters](../guides/data/monsters.md), and the ones for graphics in [Creating a
Sprite](../guides/sprites/creating-a-sprite.md#monsters).

## Objects

In `objects/objdat.tsv`:

| Column | Value |
| --- | --- |
| `id` | Only for reading |
| `file`, `animDelay`, `animLen`, `animWidth` | The graphic, see [Creating a Sprite](../guides/sprites/creating-a-sprite.md#objects) |
| `minLevel`, `maxLevel` | The dungeon levels it is on. 0 for objects that aren't placed by level |
| `levelType` | The kind of level that loads it, e.g. `DTYPE_CATHEDRAL` |
| `theme` | The kind of room that has it, e.g. `THEME_LIBRARY` |
| `quest` | The quest that has it, e.g. `Q_BUTCHER` |
| `flags` | `Animated`, `Solid` (blocks walking), `MissilesPassThrough`, `Light` (darkens away from light), `Trap` (can be trapped), `Breakable` |
| `selectionRegion` | Where you can point at it: `Bottom`, `Middle`, `Top`. Empty if you can't |

## Quests

`quests/questdat.tsv` has no ids. The quests are in the order in which they are listed in
[`quest_dialog.tsv`](#towners), after which come those of Hellfire.

| Column | Value |
| --- | --- |
| `qdlvl` | The dungeon level it is on |
| `qdmultlvl` | The same in multiplayer, `-1` if it isn't there |
| `qlvlt` | The kind of its own level, if it has one |
| `bookOrder` | Its place in the quest log |
| `qdrnd` | Not used |
| `qslvl` | Its own level, e.g. `SL_SKELKING` |
| `isSinglePlayerOnly` | `true` if multiplayer games don't have it |
| `qdmsg` | The speech the quest log shows first |
| `qlstr` | The name |

See [Quests](../guides/data/quests.md) for where each one can be.

## Shrines

In `shrines/shrines.tsv`:

| Column | Value |
| --- | --- |
| `id` | Only for reading |
| `name` | The name, without "Shrine" |
| `operateFn` | What it does, one of the game's effects |
| `powerParam1`, `powerParam2` | How strong the effect is. What they mean depends on `operateFn` |
| `gameType` | `Any`, `Single` or `Multi` |
| `minLevelType`, `maxLevelType` | The first and last kind of level it is on, e.g. `DTYPE_CATACOMBS` |
| `availableRandomEffectShrine` | `true` if the effect can be picked by a shrine with a random one |
| `cripplingEffect` | `true` if it can do lasting harm |
| `message` to `message4` | What the game says when it is used |

## Sounds

In `sound/effects.tsv`: the `id`, `flags` and the `path` of the file. `Stream` is for long sounds, that are read while
they play. `Warrior`, `Rogue` and `Sorcerer` are the voices of the heroes, `Ui` the menu and `Misc` everything else.

## Spells

All columns are explained in [Classes and Spells](../guides/data/classes-and-spells.md#spells).

## Texts

In `text/textdat.tsv`:

| Column | Value |
| --- | --- |
| `txtstrid` | The id that other tables refer to |
| `txtstr` | The text. `\n` starts a new line |
| `scrlltxt` | `true` if it scrolls in the large window, `false` if it only shows as a short message |
| `sfxnr` | The id of the voice in `sound/effects.tsv` |

## Towners

`towners/towners.tsv` is explained in [How Towners Work](../guides/npcs/how-towners-work.md).

`towners/quest_dialog.tsv` has a column for each quest, with what the towner says about it: an id from `textdat.tsv`, or
`TEXT_NONE`.
