# First Steps with Lua

!!! note "DevilutionX 1.6"
    The Lua guides are written for DevilutionX's development version, which will be released as 1.6. Older
    versions have fewer Lua functions, and some examples won't work in them.

The files of a mod replace the game's graphics and data. A Lua script lets a mod also react to what happens in the
game: show something on screen when a game starts, add an option when you talk to a towner, change what an item does
when it's used, or add a whole town. This guide makes a first script and explains how scripts run.

## A mod with a script

A mod is a folder in the `mods` folder of DevilutionX's data folder (see
[Putting the mod in DevilutionX](../../getting-started/mod-setup.md#putting-the-mod-in-devilutionx)). Its script is
`lua/mods/<name of the mod>/init.lua`, inside the mod:

```
mods/
  mymod/
    manifest.ini
    lua/mods/mymod/init.lua
    txtdata/towners/towners.tsv      (data files, if the mod changes any)
    towners/smith/smithn.cel         (graphics, if the mod replaces any)
```

The folder of the script has the same name as the mod. A mod folder that has this script is listed in Settings >
Mods, where you enable it.

`manifest.ini` is optional. It gives the name and description shown in Settings > Mods:

```ini
[mod]
name=My Mod
description=My first DevilutionX mod.
author=Me
version=1.0
```

![Settings > Mods with My Mod turned on and its description below the list](../../assets/images/lua/settings-mods.png)

Other keys of the `[mod]` section: `homepage`, `license`, `requires` (another mod that must be loaded first, one line
each), `saveExtension` (the extension of the [save
files](../../getting-started/mod-setup.md#save-games-and-multiplayer), like Hellfire's `hsv`) and `programId` (four
letters shown in the multiplayer game list).

## Hello, Tristram

Put this in `lua/mods/mymod/init.lua`:

```lua
local events = require("devilutionx.events")
local message = require("devilutionx.message")

events.GameStart.add(function()
  message("Welcome to my mod!")
end)
```

Enable the mod in Settings > Mods and start a game. The message shows in red, where the messages of other players
appear.

![Tristram at the start of a game, with "Welcome to my mod!" above the control panel](../../assets/images/lua/hello.png)

What the script does:

- `require("devilutionx.events")` loads a module of the game. Each module is a set of functions; `events` has the
    events a script can listen to. The [Lua API](../../reference/lua-api.md) lists them all.
- `events.GameStart.add(function() ... end)` adds a handler: a function the game calls each time the event happens.
    `GameStart` happens when a game starts or is loaded.
- `message(...)` shows a line of text.

The script itself runs once, when the game loads the mod. Everything that should happen later goes in a handler.

## Drawing on the screen

`GameDrawComplete` happens every time the game has drawn the screen, about 60 times a second or more. A handler of it
can draw over the game. This one shows the time at the top right, like the bundled `clock` mod:

```lua
local events = require("devilutionx.events")
local render = require("devilutionx.render")

events.GameDrawComplete.add(function()
  render.string(os.date("%H:%M"), render.screen_width() - 60, 6)
end)
```

`render.string(text, x, y)` draws text at a position in screen pixels, from the top left. Keep work in this handler
small, as it runs every frame.

## Events

| Event | When | Arguments |
| --- | --- | --- |
| `LoadModsComplete` | After all mods are loaded | |
| `GameStart` | A game is started or loaded | |
| `GameDrawComplete` | After every frame is drawn | |
| `StoreOpened` | A towner's menu opens | The towner's Lua name, e.g. `"adria"` |
| `OnMonsterTakeDamage` | A monster is hit | Monster, damage, damage type |
| `OnPlayerTakeDamage` | Your player is hit | Player, damage, damage type |
| `OnPlayerGainExperience` | Your player gains experience | Player, experience |
| `OnItemUse` | Your player uses an item from the inventory or belt | Player, item |
| `ItemDataLoaded`, `UniqueItemDataLoaded`, `MonsterDataLoaded`, `UniqueMonsterDataLoaded`, `PlayerDataLoaded` | The game has read its data files | |

Damage is in 64ths of a hit point, as the game counts it: 640 is 10 hit points.

`OnItemUse` can stop the item from doing what it normally does: if a handler returns `true`, the item is not used up
and has no effect. See [Reacting to Game Events](reacting-to-events.md) for examples.

## What a script can and can't do

Scripts run in a sandbox. They have Lua's `string`, `table`, `math`, `utf8` and `coroutine` libraries, and `os.date`,
`os.time` and `os.difftime`. They can't read or write files, start programs, or load Lua libraries from outside the
game. To split a large mod into several scripts, put them in its `lua` folder and `require` them by name:
`require("mods.mymod.towns")` loads `lua/mods/mymod/towns.lua`.

What a script can change in the game is listed in [What a Mod Can and Can't
Change](../../getting-started/what-a-mod-can-change.md).

## When something goes wrong

An error in a script doesn't stop the game. It is written to the log as `Lua error ...` with the file and the line,
and the rest of the script, or that call of the handler, is skipped. To see the log, start the game from a terminal,
or write it to a file:

```sh
devilutionx --log-to-file devilutionx.log
```

`devilutionx.log` writes your own lines to the same log, with `{}` for the values:

```lua
local log = require("devilutionx.log")
log.info("Griswold stands at {} {}", 62, 63)
```

## Trying changes

Scripts run when the game starts, and run again whenever a mod is enabled or disabled in Settings > Mods. The game
keeps each script it has read, so it runs them again as they were when it started: to try a change to a script,
restart the game. Graphics, palettes and `towners.tsv` are read each time a level loads, so for them it is enough to
load the level again. The other data files, like those of the items and monsters, are read together with the scripts:
restart the game, or turn a mod off and on again.

If you compile DevilutionX yourself, a debug build adds a Lua console and test commands to try things out faster.
They are not part of the game that players have, so keep them out of your mods: see [The Debug
Build](../debug-mode/debug-build.md).

## Sharing the mod

Pack the mod folder into an MPQ with Tools > Pack Mod to MPQ... (see
[Putting the mod in DevilutionX](../../getting-started/mod-setup.md#putting-the-mod-in-devilutionx)). The MPQ goes in
the `mods` folder like the folder did. A packed mod can be used in multiplayer and has its own heroes, see [Save Games
and Multiplayer](../../getting-started/mod-setup.md#save-games-and-multiplayer).

## Next steps

- [Adding a Dialog Option to a Towner](towner-dialog-option.md)
- [Reacting to Game Events](reacting-to-events.md)
- [Creating a Task](creating-a-task.md)
- [Creating a Town](creating-a-town.md)
- [Translating a Mod](translating-a-mod.md)
- [Moving a Towner](../npcs/moving-a-towner.md)
