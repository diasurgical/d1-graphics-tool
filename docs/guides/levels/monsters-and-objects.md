# Monsters and Objects

This guide puts monsters, barrels, candles and a chest into the map of [Creating a Map](creating-a-map.md). It works the
same for a map of the game that you have [opened from a DUN file](editing-dun-files.md).

![The monsters and objects in the second room, in the game](../../assets/images/tiled/monsters-game.png)

In Tiled, everything that isn't part of the ground or the walls is called an object, monsters too. They aren't painted
like tiles: they go on layers of their own, with tools of their own. Most problems come from mixing up the two.

## Turning on snapping

Monsters and objects stand on subtiles, and a tile has 2 × 2 of them. Let Tiled keep to those, or you only find out in
the game where something stands:

1. Choose Edit > Preferences > Interface and set Fine grid divisions to `2`. This was part of the
    [setup](../../getting-started/mod-setup.md#setting-up-the-tiled-kit).
2. Choose View > Snapping > Snap to Fine Grid. The dot shows which one is on:

![The Snapping menu with Snap to Fine Grid selected](../../assets/images/tiled/snap-fine-grid.png)

## Adding an object layer

1. Click New Layer, the first button below the list in the Layers view, and choose Object Layer.
2. Type `Monsters` as its name and press Enter.

![The New Layer menu, and the new layer selected in the list](../../assets/images/tiled/object-layer.png)

The new layer is selected. Keep an eye on this list: the selected layer decides which tools you can use and where things
end up.

A map that was opened from a DUN file mostly has the layers "Monsters" and "Objects" already. Use those.

The names only help you to find your way. Monsters and objects can even share a layer, as the game tells them apart by
their tileset. Two layers are easier though, as you can hide one with the eye next to its name.

## Placing a monster

![The four steps to place a monster](../../assets/images/tiled/insert-tile.png)

1. Select the layer "Monsters" in the Layers view.
2. Click the "monsters" tab in the Tilesets view, then the monster. Zoom out with Ctrl and the mouse wheel to see more
    of them. The Properties view shows the name of the one you clicked, here `Skeleton Captain`.
3. Click Insert Tile in the toolbar, or press T. Clicking the monster doesn't do this for you.
4. Move the mouse over the map. The monster hangs on the mouse by the middle of its picture, so look at its **feet**,
    not at the mouse pointer. Click to place it.

Each click places another one. Place three Skeleton Captains in the second room, then press S to put the tool away.

In Tiled, a monster always looks the same way. In the game it faces a random one.

### Which subtile it is on

![A skeleton and a barrel with the points they are placed at and their subtiles](../../assets/images/tiled/subtiles.png)

The thick lines are the tiles, the thin ones the subtiles. Tiled places the middle of the lower edge of the picture on a
point of the grid, here in red. The monster or object stands on the subtile **above** that point, in blue.

On the floor, what you see is what you get: if the feet are on the right spot, so is the monster. Don't go by the dark
rock. It is drawn higher than the grid.

One monster and one object fit on a subtile. If there are two monsters on the same one, only one of them is in the game.

## Placing objects

It is the same with the other tileset:

1. Add another object layer and name it `Objects`.
2. Click the "objects" tab in the Tilesets view.
3. Place three Barrels in the corner, a Candle on each side of the door, and a Large Chest at the far end. Click Insert
    Tile again if you have used another tool.

![The second room with its monsters and objects](../../assets/images/tiled/objects-placed.png)

The barrels seem to stand on top of the pillar, because Tiled draws the whole layer over the walls. In the game they are
behind it.

That also means that Tiled doesn't show you what is hidden. Keep chests and the like a little away from the two lower
walls of a room, or they are hidden behind them.

What to know about some of the objects:

| Object | |
| --- | --- |
| Doors | Not in the list. They [come with the tile](creating-a-map.md#the-door) |
| Chests | On a map of their own, a small one has one item, a normal one two and a large one three |
| Candles, crosses, torches | Light up what is around them |
| Wall torches | Made for the walls of the catacombs. They go on the subtile of the wall itself, not in front of it |
| Levers, books, stands and pedestals | Made for the quests of the game. On a map of your own most of them do nothing useful |
| Sarcophagus, large fountains | Take up more than their own subtile. A sarcophagus also takes the one behind it, a spring or murky pool 2 × 2. Leave those free |
| Light (no graphics) | Doesn't show in Tiled. It is only a light |

## Changing what is placed

Select one of the two object layers, then press S or click Select Objects in the toolbar. With the tile layer selected,
S is another tool that selects tiles.

![Moving a monster, and the menu on the right mouse button](../../assets/images/tiled/move-copy.png)

| To | Do this |
| --- | --- |
| Select | Click it. To select more, hold Shift, or drag a box around them from an empty spot |
| Move | Drag it. It snaps to the subtiles |
| Copy | Ctrl+C, then Ctrl+V. The copy appears a little above the mouse; drag it to its place |
| Delete | Press Delete |
| Turn it into another one | Click the new monster in the Tilesets view, right-click the old one in the map and choose Replace Tile |

Clicking something also selects its layer. So after moving a barrel, the next monster would go on the layer "Objects".
That isn't a problem for the game.

Duplicate Object in the menu puts the copy exactly on top of the original. Drag it away, or only one of the two is in
the game.

Clicking a selected monster again shows arrows around it. Leave them alone: a DUN file can't store a size, a rotation or
a flip.

## If something is wrong

Look at the Layers view first. With the tile layer selected, the toolbar looks like the upper one, and with an object
layer like the lower one:

![The toolbar with a tile layer selected, and with an object layer](../../assets/images/tiled/layer-tools.png)

| What you see | What to do |
| --- | --- |
| Insert Tile is gray | The tile layer is selected. Click the layer "Monsters" or "Objects" |
| The monster hangs on a blue tile, and leaves a hole in the floor when you click | Same cause: you are painting it as a tile. In the game a wall or another piece of the level would be there. Press Ctrl+Z and select the right layer |
| Nothing hangs on the mouse | Click a monster in the Tilesets view, then Insert Tile |
| You place a piece of wall | The tab of the level tileset is open, and Insert Tile uses the tile selected there. Press Ctrl+Z and go to the tab "monsters". The game ignores pieces of the level on an object layer |
| There is no tab "monsters" or "objects" | The tileset isn't in the map. [Add it](creating-a-map.md#adding-the-tilesets) |
| A monster is one subtile off in the game | It was placed without snapping, so it went to the nearest subtile. Turn it on and drag the monster a little |
| A monster or object is missing in the game | Another one is on the same subtile, or it is in the rock, or outside the map |
| Saving as DUN fails with "TypeError: Value is undefined" | Something is outside the map. Zoom out, and delete it or drag it back |

![A monster painted as a tile leaves a hole in the floor](../../assets/images/tiled/monster-as-tile.png)

### In the wall

Tiled lets you place things anywhere, also inside a wall. A tile with one of the upper walls on it is half wall and half
floor, so on that tile only the subtiles in front of the wall are free.

- A monster in the wall sticks out of it, until it walks off.
- In the middle of the rock, it can't get out and nobody can reach it. The same goes for a chest.

## Which monsters you can place

Only the ones in the tileset: the monsters of the game. These can't be placed:

- Monsters that a mod [adds](../data/monsters.md#adding-a-monster). A DUN file stores a number for each monster, and
    only the ones of the game have one.
- Unique monsters such as Gharbad.

Leave out the Golem, it belongs to the spell. The monsters of Hellfire only work when playing Hellfire.

To get a monster of your own on a map, change one of the game:

1. Pick one that you can do without, and change its row in `monstdat.tsv`, as in [Monsters](../data/monsters.md).
2. Set its `availability` to `Never`. Then it doesn't appear on the normal levels, only on maps.
3. [Export the tilesets](../../getting-started/mod-setup.md#setting-up-the-tiled-kit) again with your mod and its game
    data selected. The monster now has its new look in Tiled.

The monster changes everywhere, also on the maps of the game that use it.

A monster is as strong as its row says, no matter which level the map is on.

### How many

- Up to **196** monsters of at most **23** kinds. The game can crash with more.
- Up to **127** objects, including the doors. The rest is left out, the doors first.

## Next

Save the map. [Rooms](rooms.md) makes the walls fade when they hide the hero, and [Using a Map](using-a-map.md) gets the
map into the game. [Monsters](../data/monsters.md) shows how
to change the ones you have placed: their strength, their behavior and what they drop.
