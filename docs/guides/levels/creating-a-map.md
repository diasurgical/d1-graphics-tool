# Creating a Map

This guide makes a new map in [Tiled](https://www.mapeditor.org/): two rooms of the cathedral with a door between them,
stairs up and stairs down. It starts from nothing and goes through every setting, as a wrong one at the start gives a
map that the game can't use.

![The finished map in the game, with all lights on](../../assets/images/tiled/chapel-game.png)

You need the [Tiled kit](../../getting-started/mod-setup.md#setting-up-the-tiled-kit) with its tilesets exported and the
Tile Stamps view showing the stamps of the cathedral. If you haven't used Tiled before, do the small change in [Editing
DUN Files](editing-dun-files.md) first.

## The New Map dialog

Open `diablo.tiled-project` and choose File > New > New Map. Fill in the dialog like this:

![The New Map dialog with the settings for a map of Diablo](../../assets/images/tiled/new-map.png)

| Field | Set it to | Why |
| --- | --- | --- |
| Orientation | **Isometric** | The game looks at its levels from a corner. Not "Isometric (Staggered)", which is a different grid |
| Tile layer format | Leave it | Only changes how Tiled writes its own file |
| Tile render order | Leave it | Has no effect on an isometric map |
| Map size | **Fixed** | A DUN file has a fixed size. "Infinite" doesn't work |
| Map size, Width and Height | **24** and **14** for this guide | How many tiles the map has, see below |
| Tile size, Width | **128 px** | The size of a tile on the ground, the same for every level type |
| Tile size, Height | **64 px** | Half the width. The pictures in the tileset are taller, but that doesn't matter here |

With these values the dialog says "2432 x 1216 pixels". Click OK. Tiled remembers the settings for the next map, so then
only the size is left to fill in.

### How large to make it

The size is in tiles. Each tile is 2 × 2 of the squares that heroes and monsters stand on, so this map is 48 × 28
squares in the game.

- The largest map is **40 × 40** tiles, the size of a whole dungeon level. The game can crash on a larger one. A [town
    of your own](../lua/creating-a-town.md#a-map-of-your-own) has its own limit.
- Small maps are fine. The game fills everything around the map with rock.
- A map that takes the [place of one of the game's](using-a-map.md#giving-it-a-place-in-the-game) mostly has to keep the
    size of the original.

If you don't know yet, start a bit too large. You can change the size later.

### If a setting was wrong

You don't have to start over. Choose Map > Map Properties, and change it in the Properties view:

![The properties of the map](../../assets/images/tiled/map-properties.png)

| What you see | What to change |
| --- | --- |
| The grid is made of squares | Orientation to Isometric |
| The grid is a diamond, but the tiles overlap or have gaps | Tile Size to 128 and 64 |
| There is no border around the map and you can draw anywhere | Uncheck Infinite |
| The map is too small or too large | Click Resize Map. The offset in that dialog moves what you have already drawn |

## Saving it

Choose File > Save and save the map as `chapel.tmx` in the folder of the kit, next to `example.tmx`.

TMX is the format of Tiled itself. Always keep it, and work in it: the game needs a DUN file, but that one is made from
the TMX when the map is done.

## Adding the tilesets

1. Choose Map > Add External Tileset.
2. Go to the `tilesets` folder of the kit, and select `cathedral_mega.tsx`, `monsters.tsx` and `objects.tsx`. Hold Ctrl
    to select more than one.
3. Click Open.

The Tilesets view at the bottom right now has a tab for each:

![The new map with its layer and its three tilesets](../../assets/images/tiled/new-map-tilesets.png)

Add only **one** level tileset, the one of the level type you are making ([the
list](editing-dun-files.md#opening-a-map)). A DUN file can't mix them. The monsters and objects are only needed once you
place some, but then they are already there.

!!! note
    If Tiled asks about the number of columns of a tileset, choose No.

## The layers

The new map has one layer, "Tile Layer 1". It is all you need for now.

- **Keep its name.** The rules that add shadows look for a layer with exactly this name.
- **Don't add a second tile layer.** The DUN file has room for one, and the top one would replace the whole map, also
    where it is empty.

[Monsters and objects](monsters-and-objects.md) go on object layers of their own, which you add when you place the first
one.

## The rooms

The `Chamber` stamp is a whole room of 11 × 11 tiles, with walls, floor and four pillars.

1. Select "Tile Layer 1" in the Layers view.
2. Type `chamber` in the filter of the Tile Stamps view and click the stamp. The room now hangs on the mouse.
3. Move the mouse until the status bar at the bottom left shows `6, 6`, the tile in the middle of the room. Click. This
    leaves one row of empty tiles above the room.
4. Move to `16, 6` and click again. The second room overlaps the edge of the first, so they share one wall.

![Placing the first room, and the map with both rooms](../../assets/images/tiled/chambers.png)

The blue marker is drawn a little lower than the tiles themselves. Go by the see-through preview of the stamp, or by the
numbers in the status bar.

Ctrl+Z takes back a click.

### Rooms of another size

A room is a ring of tiles around a floor. To make one of any size, draw the ring yourself:

![A small room with the tiles of each side numbered](../../assets/images/tiled/room-tiles.png)

| | Part of the room | Stamp | ID in the tileset |
| --- | --- | --- | --- |
| 1 | Top corner | `Wall corner` | 3 |
| 2 | Upper right wall | `Wall V` | 1 |
| 3 | Upper left wall | `Wall H` | 0 |
| 4 | Right corner | | 22 |
| 5 | Lower right edge | | 17 |
| 6 | Bottom corner | | 19 |
| 7 | Lower left edge | | 18 |
| 8 | Left corner | | 23 |
| 9 | Floor | `Floor` | 12 |

The two lower sides are rock with only the top of a wall on it, so you can look into the room. There are no stamps for
them; pick them in the Tilesets view. When you click a tile there, the Properties view shows its ID.

## The stairs

1. Click the `Entrance` stamp, the stairs up. Place it in the upper right wall of the first room, with the mouse at
    `5, 1`. It replaces a part of the wall and sticks out into the rock behind it.
2. Click the `Exit` stamp, the stairs down. It stands free on the floor. Place it in the second room, at `19, 6`.

The stamps only draw the stairs. Where they lead isn't stored in the map: the game decides for each level which squares
take you to another one.

## The door

There is no stamp for a door in the cathedral, it is a tile of the tileset:

1. Click the "cathedral" tab of the Tilesets view. Zoom out with Ctrl and the mouse wheel to see more tiles at once.
2. Click the door that faces the same way as the wall you want it in. The wall between the rooms is an upper left wall,
    which takes the tile with ID 24. The one for an upper right wall is next to it, ID 25.

    ![The door with ID 24 selected in the tileset](../../assets/images/tiled/door-tile.png)

3. Click on the wall between the rooms, at `11, 5`. The door replaces that piece of wall.

You don't need to add an object for it: the game sees the tile and makes it a door that opens and closes. The doors of
the catacombs, the caves and the crypt work the same way.

## The rock

An empty cell of the map isn't rock. The game turns it into **floor**, so without this step there would be a strip of
floor around the rooms.

1. In the Tilesets view, click the plain rock: the dark ground without any wall on it, ID 21.
2. Pick the Bucket Fill Tool (F) and click anywhere outside the rooms. It fills all the empty cells around them.

![The rooms with their stairs, and the map with the door and the rock](../../assets/images/tiled/stairs-door-rock.png)

If the rock fills a room as well, there is a hole in its walls. Press Ctrl+Z, close it and fill again.

### Leaving the floor empty

You can use the same thing for the floor and leave it empty inside a room. In the cathedral the game then picks one of
three floor tiles at random for each empty cell, as it does in its own levels, so a large floor doesn't look like the
same tile over and over. A floor tile that you place yourself always stays as you placed it.

In the other dungeons, every empty cell gets the same floor tile. In the town, it becomes plain ground.

Do it last, after [adding the shadows](stamps.md#shadows): they are only added on floor that you have placed. Then pick
the Eraser (E) and wipe the plain floor. Leave the floor tiles that have a shadow on them.

### Other level types

| Level | Rock | Floor |
| --- | --- | --- |
| Cathedral | 21 | 12 |
| Catacombs | 11 | 2 |
| Caves | 7 | 6 |
| Hell | 29 | 5 |
| Crypt | 21 | 12 |
| Hive | 7 | 6 |

These are the IDs of the tiles in their tileset.

## Next

Save the map. Continue with [Stamps](stamps.md) to make the walls less uniform and to add a row of arches with shadows,
then with [Monsters and Objects](monsters-and-objects.md) and [Rooms](rooms.md). [Using a Map](using-a-map.md) gets it
into the game, which you can do at any point.
