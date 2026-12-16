# The Debug Build

!!! warning "Only for development"
    Everything on this page needs a debug build of DevilutionX, which you compile yourself. The releases that players
    download don't have the console, the `dev` module or the `+` commands. Use them to test a mod, never inside one:
    a mod that calls `dev` fails for every player.

A debug build of DevilutionX has a Lua console, where you type Lua while the game runs, and a `dev` module with
commands for testing: go to a level, call a towner, spawn monsters and items, change your stats. With them you can
check a change in a few seconds, without playing to the place where it happens.

## Building it

Follow DevilutionX's [building guide](https://github.com/diasurgical/devilutionX/blob/master/docs/building.md), with
the build type set to `Debug`:

```sh
cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build-debug -j 8
```

Debug mode is the CMake option `DEBUG`, on by default in a `Debug` build; a `Release` build gets it with `-DDEBUG=ON`.
A `Debug` build shows it in the version at the bottom left of the main menu, such as `v1.6.0-dev-Debug-804ec9854`.

A `Debug` build also turns on the address sanitizer, which makes the game slower and reports memory errors. Add
`-DASAN=OFF` to the first command to leave it out.

## The console

Press `` ` `` (the key left of 1) in a game to open the console. Type Lua and press Enter; the line runs at once and its
result is printed. Esc closes the console.

As you type, the console suggests the modules and functions that fit, with what they do. Type `dev.` to browse the
test commands.

![The Lua console over the town, with two commands and their output](../../assets/images/debug-mode/console.png)

| Key | Does |
| --- | --- |
| Enter | Runs the line, or fills in the selected suggestion |
| Tab | Fills in the selected suggestion |
| Shift+Enter | Starts a new line, for longer code |
| Up, Down | Selects a suggestion, or fills in an earlier line |
| PageUp, PageDown | Scrolls the output |
| Ctrl+L | Clears the output |
| Esc | Closes the suggestions, then the console |

These modules are already loaded under their short names: `events`, `player`, `towners`, `items`, `audio`, `render`,
`message`, `log`, `i18n`, `inspect` and `dev`. The others of the [Lua API](../../reference/lua-api.md), such as
`towns`, `game` and `monsters`, need `require` first. Variables you set stay for the next lines.

```lua
towns = require("devilutionx.towns")
p = player.self()
print(p.position.x .. ", " .. p.position.y)
```

`print` separates several values with a tab, which the console shows as nothing, so join them with `..` as above.

## Commands on the command line

Start the game with `+` followed by Lua, and the line runs in the console when the first game starts. Several `+`
lines run in order:

```sh
devilutionx "+dev.player.god(true)" "+dev.level.warp.dungeon(1)"
```

This starts every test game invulnerable, in the first level of the cathedral. Put each line in quotes, so the shell
leaves the parentheses alone. Put a `warp` last: the lines all run before the game changes level, so a monster can't
be spawned in the dungeon this way.

## The `dev` module

| Command | Does |
| --- | --- |
| `dev.towners.visit(name)` | Takes you to a towner, such as `"cain"` |
| `dev.towners.talk(name)` | Opens the towner's menu, wherever you are |
| `dev.level.warp.dungeon(n)` | Goes to dungeon level `n`, `0` for the town |
| `dev.level.warp.quest(n)` | Goes to a quest level |
| `dev.level.warp.map(path, dunType, x, y)` | Goes to a level made from a [DUN file of your own](../levels/using-a-map.md#trying-it) |
| `dev.level.seed(n)` | Shows the seed that level `n` is generated from |
| `dev.level.reset(n, seed)` | Makes level `n` again the next time you enter it, from `seed` if given. Not the level you are on |
| `dev.level.map.reveal()`, `hide()` | Shows or hides the whole automap |
| `dev.level.exportDun()` | Saves the current level as a DUN file in the folder the game was started from. Delete the file before saving the same level again, as it is added to the end |
| `dev.monsters.spawn(name, count)` | Spawns monsters next to you, such as `"Zombie"` |
| `dev.monsters.spawnUnique(name, count)` | Spawns a unique monster |
| `dev.items.spawn(name)` | Drops an item at your feet, such as `"Elixir of Strength"` |
| `dev.items.spawnUnique(name)` | Drops a unique item |
| `dev.player.god(on)` | Turns invulnerability on or off |
| `dev.player.invisible(on)` | Monsters don't see you |
| `dev.player.stats.adjustHealth(n)`, `adjustMana(n)` | Adds `n` to your life or mana; negative takes it away |
| `dev.player.stats.levelUp(n)` | Gains `n` character levels |
| `dev.player.stats.setAttrToMax()` | Sets strength, magic, dexterity and vitality to their maximum |
| `dev.player.gold.give(n)` | Gives you gold |
| `dev.player.spells.setLevel(n)` | Sets every spell to level `n` |
| `dev.player.trn.plr(name)`, `mon(name)`, `clear()` | Draws you with a [TRN file](../palettes/trn-files.md) from `plrgfx` or `monsters` |
| `dev.quests.activate(id)`, `activateAll()` | Makes quests available |
| `dev.search.monster(name)`, `item(name)`, `object(name)` | Marks where they are on the automap |
| `dev.display.grid(on)` | Draws the outline of every tile |
| `dev.display.fullbright()` | Turns lighting off, so everything is fully lit, or on again |
| `dev.display.tileData(name)` | Writes a value on every tile: `"coords"` its coordinates, `"solid"` whether it blocks. Without a name, lists the names |

Names are those the game shows, in English. [Testing Mods with the Console](testing-with-the-console.md) puts the
commands to work.
