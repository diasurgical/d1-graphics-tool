# Moving a Towner

A towner stands where its data puts it when the town loads. In Tristram that is the `towners.tsv` of
[How Towners Work](how-towners-work.md); in a town made with Lua it is the town's list of NPCs. A Lua script can't
move a towner while the game runs: change its place in the data, and it stands there the next time the town loads.

This guide moves Griswold from his forge to the town square, by the well.

## Coordinates

Positions are tiles of the map, counted from the top corner of the map: x grows to the bottom right of the screen,
y to the bottom left. They are the small tiles that the player walks on, half the size of the tiles of a DUN file.
The map is 112 of them on each side, and Tristram fills the part from 10 to 84.

The easiest way to find a tile is to stand on it. This Lua mod shows the tile you are on at the top left of the
screen (see [First Steps with Lua](../lua/first-steps.md) to set it up):

```lua
local events = require("devilutionx.events")
local player = require("devilutionx.player")
local render = require("devilutionx.render")

events.GameDrawComplete.add(function()
  local me = player.self()
  if me ~= nil then
    render.string(string.format("x %d  y %d", me.position.x, me.position.y), 10, 10)
  end
end)
```

Walk to where Griswold should stand and note the numbers. A tile next to the well works, e.g. x 62, y 68.

## Moving him in Tristram

1. Copy `assets/txtdata/towners/towners.tsv` of DevilutionX to `mymod/txtdata/towners/towners.tsv`. If your mod
    is used with Hellfire, copy `mods/hf/txtdata/towners/towners.tsv` instead, which also has Hellfire's towners.
2. Open the copy in a text editor or a spreadsheet. Keep the tabs between the columns: a spreadsheet must save it as
    tab-separated text, without quotes.
3. In the row of `TOWN_SMITH`, change `position_x` from 62 to the x you noted, and `position_y` from 63 to the y.
4. Enable the mod and enter the town. Griswold stands at his new place, and talking to him opens his store as before.

    ![Griswold by the well at 62, 68, with the coordinates mod at the top left](../../assets/images/npcs/griswold-moved.png)

The mod needs a Lua script to be listed in Settings > Mods; the one that shows the coordinates will do. A mod with
only data files is enabled in `diablo.ini`, see
[Putting the mod in DevilutionX](../../getting-started/mod-setup.md#putting-the-mod-in-devilutionx).

## Picking a good tile

- To talk to a towner, the player stands next to it, so the player must be able to reach a tile next to it. The
    towner's own tile can even be one the player can't walk on: Griswold stands behind his counter, on a solid tile.
- Not where the player has to pass: the player walks around a towner, not through it.
- Keep away from the stairs, the entrances to the dungeon, and the four tiles in front of the cathedral where
    players arrive through a town portal (x 57 to 63, y 40).
- A cow takes four tiles: its own tile and the ones to the north, north-west and north-east of it.
- Every towner stands on a tile of its own. Two towners on the same tile are drawn, but only one of them can be talked
    to.

## Moving a towner in your own town

In a town made with Lua, every towner is placed in the list of NPCs of `towns.register`, by its role:

```lua
npcs = {
  { role = "smith", x = 62, y = 68 },
},
```

See [Creating a Town](../lua/creating-a-town.md) for the whole town.
