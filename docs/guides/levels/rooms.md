# Rooms

In the levels of the game, a wall fades when it would hide the hero. On a map of your own it doesn't, until you tell the
game where the rooms are. This guide adds them to the map of [Creating a Map](creating-a-map.md).

![The hero behind the wall between the rooms, without rooms on the left and with them on the right](../../assets/images/tiled/rooms-game.png)

Without rooms the map works, so do this last, when the walls are where you want them.

Each subtile has the number of the room it belongs to. The game uses the numbers for two things:

- **Walls.** When the hero sees into a room, the walls with the number of that room fade.
- **Monsters.** Some of them [behave differently](#what-it-does-to-monsters) when the hero is in the same room.

## Adding the layer

1. Click New Layer below the list in the Layers view and choose Object Layer.
2. Name it `Transparency`, with a capital T. The kit only looks for rooms on a layer with exactly this name.
3. With the layer selected, set Color in the Properties view to something bright. The default gray is hard to see on the
    floor. The color is only for you, the game doesn't use it.
4. Choose View > Show Object Names > For All Objects, to see the numbers on the map.

[Snap to Fine Grid](monsters-and-objects.md#turning-on-snapping) has to be on, as for the monsters.

A map of the game that was [opened from a DUN file](editing-dun-files.md) mostly has this layer already, with a shape
for each room.

## Drawing the rooms

A room is a rectangle around its floor, and its name is the number of the room:

1. Click Insert Rectangle in the toolbar, or press R.
2. Start at the top corner of the floor in the first room, where the two upper walls meet the ground. Drag straight down
    the screen and release.
3. In the Properties view, set Name to `1`.
4. Compare the position and the size with the table, and type in the right values if they differ.
5. Draw the second room the same way and name it `2`.

| Room | X | Y | W | H |
| --- | --- | --- | --- | --- |
| 1 | 96 | 96 | 640 | 672 |
| 2 | 736 | 96 | 672 | 672 |

![The two rooms, with the second one selected](../../assets/images/tiled/rooms-drawn.png)

The shapes seem to end in the rock. They are right: the walls and the rock are drawn higher than the grid.

### Where a room starts and ends

A wall takes the number of the room **behind** it, the one it would hide. So a room has its two lower walls, but not its
two upper ones:

- The **upper** edges of the shape run along the foot of the walls, where the floor begins. That is the middle of the
  tile with the wall on it.
- The **lower** edges depend on what is in front of the wall. With rock, the room has the whole tile of the wall.
  Otherwise the rock still hides the legs of the hero.
- Where another room follows instead, the edge runs through the middle of the tile, and the next room starts on the same
  line.

In numbers, a tile is 64 and a subtile 32. For a room with its top corner on the tile `1, 1`:

- X and Y are the position of that tile times 64, plus 32: `1 × 64 + 32 = 96`.
- W and H are the size of the room in tiles, with the walls on both sides, minus 1, times 64: `(11 - 1) × 64 = 640`. Add
  32 on the sides that end in rock: `640 + 32 = 672`.

The most common mistake is to start at the edge of the wall instead:

![The second room starts at the foot of the wall on the left, and in the wall on the right](../../assets/images/tiled/rooms-wall.png)

The wall between the rooms then belongs to the second one. It hides the hero in the first room, and fades when the hero
is in the second room, where it isn't in the way:

![With the wall in the wrong room, it hides the hero in the first room and fades for the second](../../assets/images/tiled/rooms-wrong-game.png)

### Other shapes

For a room that isn't a rectangle, click Insert Polygon or press P. Click each corner, then the first one again to close
it. Keep the sides along the grid. With a slanted side, a subtile is in the room if its middle is.

You can also use several rectangles with the same number.

Only rectangles and polygons work. Tiled shows a message for each other shape when you save the map as DUN, and leaves
it out. A rotation is ignored.

### Shapes on top of each other

Where shapes overlap, the one that was drawn last counts. This makes it easy to cut a small room out of a large one. The
Objects view, a tab next to the Layers view, lists the last one at the top:

![The Objects view with the rooms, the one at the top counts](../../assets/images/tiled/rooms-order.png)

To change the order, select a shape there and use the arrow buttons below the list.

## Choosing the numbers

Use 1 for the first room, 2 for the next and so on, up to **127**. The order doesn't matter. The game can crash with a
higher number.

A shape without a name is room 1. The number has to come first: `2 library` is room 2, but `library` is room 1.

| | Walls | Monsters |
| --- | --- | --- |
| **Each room its own number** | Fade for the rooms the hero can see into | Circle within their room |
| **The same number for two rooms** | Fade in both as soon as the hero sees into one of them. The walls of a room that isn't open yet look wrong then | Act as if it is one room |
| **Several numbers in one room** | No difference, as the hero sees all of the room. A wall with a number that the hero can't see stays solid | Stop circling at the line between them |
| **0, or no shape** | Never fade | All of it is one room |

- **Doorways** are part of the wall, so they have the number of the room behind the wall. A closed door blocks the view,
    and the walls of the next room stay solid until it is opened. Through an open door or an arch the hero sees both
    rooms, and the walls of both fade.
- **Halls and passages** are rooms too. Give each its own number.
- **The rock** behind the walls needs no number, only the tiles of the walls themselves.

### Where walls can fade

A wall also needs the flag [Transparent](../tilesets/tileset-properties.md) in its tileset. The cathedral, the
catacombs, hell and the crypt have it. The caves and the hive don't, so there the rooms only matter for the monsters.

Rooms in the maps of the town do nothing. The same goes for maps that the game puts into a random level, as it finds the
rooms of the whole level by itself.

Three quest levels take their rooms from another map than the one with the final walls:

| Level | Rooms from |
| --- | --- |
| Skeleton King's Lair | `levels/l1data/sklkngt.dun` |
| Chamber of Bone | `levels/l2data/bonechat.dun` |
| Archbishop Lazarus' Lair | `levels/l1data/vile1.dun` |

## What it does to monsters

Some monsters don't walk straight at the hero, but circle around first. They only do this while they are in the same
room as the hero. When the hero leaves it, they stop and attack in the normal way. In a map without rooms everything has
the number 0, so they also circle when they see the hero through an open door.

What counts is the [`ai`](../data/monsters.md#how-it-behaves) of the monster:

| `ai` | Monsters | Distance | In another room |
| --- | --- | --- | --- |
| `GoatMelee` | Flesh, Stone, Fire and Night Clan with a mace | 4 or more | Walks up to the hero |
| `Rhino` | Horned Demon, Mud Runner, Frost Charger, Obsidian Lord | 5 or more | Charges or walks up without circling |
| `Acid` | Acid Beast, Poison Spitter, Pit Beast, Lava Maw, Spider Lord (Hellfire) | 3 or more | Spits or walks up |
| `Magma` | Magma Demon, Blood Stone, Hell Stone, Lava Lord | 3 or more | Throws or walks up |
| `Storm` | Red Storm, Storm Rider, Storm Lord, Maelstrom | 3 or more | Throws or walks up |
| `BoneDemon` | Bone Demon (Hellfire) | 3 or more | Throws or walks up |
| `Mega` | Slayer, Guardian, Vortex Lord, Balrog | 3 or 4 | Breathes fire or walks up |
| `Counselor` | Counselor, Magistrate, Cabalist, Advocate | 2 or more | Fades out and comes back on the spot, instead of moving around unseen |
| `SkeletonKing` | Skeleton King | 3 or more | Raises skeletons or walks up |
| `Diablo` | Diablo | 3 or more | Casts or walks up |
| `HorkDemon` | Hork Demon (Hellfire) | 5 or more | Sends its spawn or walks up |

The distance is the one at which they start to circle, in subtiles. Gharbad the Weak acts like `GoatMelee`, and Zhar the
Mad and Archbishop Lazarus like `Counselor`. Other unique monsters have an `ai` of their own in `unique_monstdat.tsv`,
which can differ from the rest of their kind.

All others, such as zombies, skeletons, archers and succubi, don't look at the room for how they move.

Every monster uses the room to pick its target when there is more than one: several heroes, or a hero and a Golem. It
goes for one in its own room first, even if another one is closer. A Golem picks its enemies the same way.

## Checking it in the game

In a [debug build](../debug-mode/debug-build.md) you can see the numbers. [Export the
map](using-a-map.md#exporting-the-map) to your mod as `levels/chapel/chapel.dun`. Start a game and type in the console:

```lua
dev.level.warp.map("levels\\chapel\\chapel", 1, 37, 30)
dev.display.tileData("dTransVal")
```

![The number of the room on each subtile](../../assets/images/tiled/rooms-numbers.png)

`1` is the cathedral, and `37, 30` is where the hero arrives: a subtile of the map plus 16. This is the spot behind the
wall, so it should be faded.

- The numbers on the wall are those of the room behind it.
- A subtile without a number has 0.
- Hold Alt to see the walls solid, and release it to compare.
- `dev.display.tileData("clear")` removes the numbers.

Start the game again after each change to the map.

### If something is wrong

| What you see | What to do |
| --- | --- |
| There are no numbers | The layer isn't named `Transparency`, or the map wasn't exported again |
| All numbers are 1 | The shapes have no name, or it doesn't start with the number |
| A wall hides the hero, or only the legs | It has the number of the room in front, or none. Compare the [edges of the shape](#where-a-room-starts-and-ends) |
| A wall fades that doesn't hide anything | It has the number of the room in front of it. Move the upper edge of that shape to the foot of the wall |
| The numbers are one subtile off | The shape was drawn without snapping. X, Y, W and H must be multiples of 32 |
| A piece of a room has the number of another | A shape overlaps it. [Change the order](#shapes-on-top-of-each-other) |

## Next

[Using a Map](using-a-map.md) gives the map a place in the game where players can get to it.
