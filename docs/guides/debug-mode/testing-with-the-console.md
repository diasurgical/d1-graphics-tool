# Testing Mods with the Console

!!! warning "Only for development"
    These recipes use the console and the `dev` module of a [debug build](debug-build.md). They help you test a
    mod; the mod itself must not use them.

Each recipe below sets up one thing to check, in a few lines typed in the console (`` ` ``). They are the steps used
to take the screenshots of the guides.

## Find the coordinates of a tile

To [move a towner](../npcs/moving-a-towner.md) or place the people of a [new town](../lua/creating-a-town.md), you
need tile coordinates. Write them on every tile:

```lua
dev.display.tileData("coords")
```

![The town with the coordinates of each tile written on it](../../assets/images/debug-mode/tile-coords.png)

Run it again with `"solid"` to see which tiles block walking, and with `"clear"` to remove the text.
`dev.display.grid(true)` draws the outline of each tile.

## Check a dialog option

A [dialog option](../lua/towner-dialog-option.md) often shows only in some cases. To see "Restore my mana" at
Cain's, spend some mana first, then open his menu:

```lua
dev.player.stats.adjustMana(-5)
dev.towners.talk("cain")
```

![Cain's menu with the option the mod adds](../../assets/images/lua/cain-option.png)

`dev.towners.talk` opens the menu from anywhere in the town; `dev.towners.visit("cain")` takes you next to him
instead.

## Compare a level before and after a change

The game makes each dungeon level from a seed. To see the same spot twice, for example before and after a [new
palette](../palettes/high-contrast-palette.md), read the seed of the level and make the level again from it.

1. In the town, read the seed of level 1 and remember it:

    ```lua
    dev.level.seed(1)
    ```

2. Make the level from that seed and go there. Take the first screenshot:

    ```lua
    dev.level.reset(1, 3317895112)
    dev.level.warp.dungeon(1)
    ```

3. Quit, enable or change the mod, and start the game again with the same hero.
4. Run the two lines of step 2 again. You arrive at the same spot of the same level.

![The same spot of the cathedral, with the original palette and the mod's](../../assets/images/palettes/high-contrast-game.png)

`dev.level.reset` doesn't work on the level you stand on, so run it from the town or another level.

## Fight safely

To try an [event handler](../lua/reacting-to-events.md) that reacts to damage, turn on god mode and call a monster
next to you:

```lua
dev.player.god(true)
dev.level.warp.dungeon(1)
```

Once you are there:

```lua
dev.monsters.spawn("Zombie")
```

![A Zombie hit by a crushing blow, with the text of the mod above it](../../assets/images/lua/crushing-blow.png)

## Get an item to use

To check an `OnItemUse` handler, drop the item at your feet and pick it up:

```lua
dev.items.spawn("Elixir of Strength")
```

Use it from the inventory: in the town, the "No elixirs in town" handler of [Reacting to Game
Events](../lua/reacting-to-events.md#no-elixirs-in-town) stops it.

## Start every test the same way

Put the setup on the command line, and it runs as soon as the first game starts:

```sh
devilutionx "+dev.player.god(true)" "+dev.level.warp.dungeon(1)"
```

Remember that a changed script needs the game to start again (see [Trying
changes](../lua/first-steps.md#trying-changes)), so the `+` lines save the most time.
