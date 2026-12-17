# Quests

This guide changes the quests of the game: their name, what is said about them, and the level they are on. New quests
can't be added, but a script can make [a small task](../lua/creating-a-task.md) of your own.

!!! note "DevilutionX 1.6"
    This page is about DevilutionX's development version, which will be released as 1.6.

![The quest log with "The Fallen Star" in place of The Magic Rock](../../assets/images/data/quest-log.png)

## What you can change

The quests are in `quests/questdat.tsv`. Copy
[the original](https://github.com/diasurgical/devilutionX/blob/master/assets/txtdata/quests/questdat.tsv) to
`mymod/txtdata/quests/` and edit it. Keep the rows in order, as the game knows each quest by its position.

| Column | Value |
| --- | --- |
| `qlstr` | The name, in the quest log and in the menus of the towners |
| `qdlvl` | The dungeon level it is on |
| `qdmultlvl` | The same for multiplayer |
| `bookOrder` | Its place in the quest log, from low to high |
| `qdmsg` | The speech the quest log plays. Many quests change it along the way |

Leave the other columns as they are. Only `qlvlt` can change, for [a map of your
own](../levels/using-a-map.md#the-poisoned-water-supply) in the Poisoned Water Supply.

How a quest plays out is part of the game: who starts it, what you have to do and what you get. What you can change
around it is in other tables:

- **What the towners say** is in [`text/textdat.tsv`](../../reference/data-tables.md#texts). Change the text of the id,
    and leave the id itself.
- **What each towner says about a quest** when you ask is in
    [`towners/quest_dialog.tsv`](../../reference/data-tables.md#towners).
- **The monster** of the quest, such as Gharbad or the Butcher, is in
    [`monsters/unique_monstdat.tsv`](monsters.md#unique-monsters).
- **The item** you look for and the one you get are in [`items/itemdat.tsv`](items.md#the-values-of-an-item) and
    [`items/unique_itemdat.tsv`](items.md#unique-items).

## Example: a fallen star

In The Magic Rock, Griswold asks for a piece of the heavens that fell to earth. This gives the quest a new name, and
moves it from level 5 to level 7.

Find the row that ends in `The Magic Rock`, and change two values:

| Column | Before | After |
| --- | --- | --- |
| `qdlvl` | `5` | `7` |
| `qlstr` | `The Magic Rock` | `The Fallen Star` |

The stand the rock lies on is only loaded on level 5. Copy
[`objects/objdat.tsv`](https://github.com/diasurgical/devilutionX/blob/master/assets/txtdata/objects/objdat.tsv) to
`mymod/txtdata/objects/` as well, and change the row of `OBJ_STAND`:

| Column | Before | After |
| --- | --- | --- |
| `minLevel` | `5` | `7` |
| `maxLevel` | `5` | `7` |

Enable the mod and start a new game. The rock now lies on level 7, and the quest log has the new name. The item is still
called Magic Rock, until you change its `name` in `itemdat.tsv` too.

## Moving a quest

A quest needs the rooms and objects of its kind of level, so it can only move within these:

| Quest | Level | Can be on | Its own large room |
| --- | --- | --- | --- |
| Poisoned Water Supply | 2 | 1–4 | |
| The Butcher | 2 | 1–4 | Yes |
| The Curse of King Leoric | 3 | 1–4 | Yes |
| Ogden's Sign | 4 | 1–4 | Yes |
| Gharbad The Weak | 4 | 1–4 | |
| The Magic Rock | 5 | 5–8 | |
| Valor | 5 | 5–8 | Yes |
| The Chamber of Bone | 6 | 5–8 | Yes |
| Halls of the Blind | 7 | 5–8 | Yes |
| Zhar the Mad | 8 | 5–8 | |
| Black Mushroom | 9 | 9–12 | |
| Anvil of Fury | 10 | 9–12 | Yes |
| Warlord of Blood | 13 | 13–14 | Yes |
| Lachdanan | 14 | 13–14 | |

Leave Archbishop Lazarus, Diablo and the quests of Hellfire where they are, as the game expects them on their level.

- **Only one large room fits on a level.** Never put two of those quests on the same one. A new game leaves some quests
    out at random, but players can turn that off, so it isn't enough that the two rarely meet.
- **Some monsters have to move along.** For Gharbad, Zhar, Ogden's Sign (Snotspill), Lachdanan and the Warlord of Blood,
    set `level` in `unique_monstdat.tsv` to the same level. Without it the monster isn't there.
- **Two objects have to move along.** For The Magic Rock that is `OBJ_STAND`, as in the example above, and for The
    Chamber of Bone the book that opens it, `OBJ_BOOK2R`.
- **The towners don't follow.** They start to ask for help once you have been on a certain level, and those levels are
    fixed:

    | Quest | Asked for after visiting |
    | --- | --- |
    | Poisoned Water Supply | Level 1 or 5 |
    | The Curse of King Leoric | Level 2 or 4 |
    | Ogden's Sign | Level 3 or 4 |
    | The Magic Rock | Level 4 or 5 |
    | Anvil of Fury | Level 9 or 10 |

- **Check the speeches.** Some name the level, such as Ogden's "entombed three levels below" about King Leoric.
- **Lachdanan's Golden Elixir** is always one level below him.

## Leaving out a quest

Put a quest on a level that doesn't exist, such as `25`, and it can't be found. Do the same with `qdmultlvl` if it isn't
`-1`. This is enough for the quests that start in the dungeon: Gharbad, Zhar, Valor, Halls of the Blind, The Chamber of
Bone, Black Mushroom, Warlord of Blood and Lachdanan. For The Butcher, also take the wounded townsman out of
[`towners/towners.tsv`](../../reference/data-tables.md#towners). The other quests start with a towner, who still asks for
help.

## Trying it

The levels of the quests are in the saved game, so start a new one to see a quest move. A new name shows in old games as
well.

A game doesn't have all quests. To get them all, turn off Settings > Gameplay > Randomize Quests before you start it. In
a [debug build](../debug-mode/testing-with-the-console.md) you can go straight there:

```lua
dev.level.warp.dungeon(7)
dev.search.item("Magic Rock")
```

This marks the rock on the automap. `dev.quests.all()` lists the quests of the game. The ones with `active=0` were left
out.
