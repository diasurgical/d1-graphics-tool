# Stamps

A stamp is a ready-made piece of a map: a wall, a pillar, stairs or a whole room. The kit has a folder of them for each
level type. This guide shows how to place them, what their variations are, how to make your own, and how to add the
shadows afterwards. It continues with the map of [Creating a Map](creating-a-map.md).

Stamps only store which tiles to place, not how they look. If your mod changes a tileset, [export the
tilesets](../../getting-started/mod-setup.md#setting-up-the-tiled-kit) again with the mod selected, and both the stamps
and your maps show its graphics.

## Placing a stamp

1. Open the Tile Stamps view. If it shows another level type, click the folder button at its bottom right and select the
    right folder in `stamps`.
2. Select the layer "Tile Layer 1".
3. Click the stamp. It hangs on the mouse, and you see it in the map before you place it.
4. Click to place it once, or hold the mouse button and drag to draw a whole row.

Type in the filter to find a stamp by its name. `H` and `V` are the two directions of a wall: `Wall H` is for the upper
left side of a room, `Wall V` for the upper right.

Don't flip or rotate a stamp with the buttons or the X, Y and Z keys. Tiled shows it, but a DUN file can't store it, and
in the game the tile is back the way it was.

## Variations

A stamp with an arrow in front of it has several versions of the same piece: a wall with a crack, with blood on it, or
plain. Each time you click, Tiled picks one at random.

![The variations of the Wall V stamp with their probability](../../assets/images/tiled/stamp-variations.png)

The number is how often a version is picked compared to the others. Of the 21 parts of `Wall V`, the plain wall has 10.
To change it, double-click the number.

- To make a wall less uniform, drag `Wall V` over the upper right wall of the second room. Drag again if you don't like
    the result. Stop before doors and stairs, as they would be replaced.
- To place one version only, click the arrow to open the stamp and click the version you want.

## Shadows

Arches let light through, so in the levels of the game they have a shadow on the floor behind them. The stamps `Arch H`
and `Arch V` are only the arches. AutoMap adds the shadows for the whole map at once.

Make a row of arches in the first room:

1. Open the `Arch H` stamp with its arrow and click the first version, the plain arch.
2. Drag from `2, 9` to `10, 9`, from wall to wall.
3. Choose Map > AutoMap (Ctrl+M).

![The arches before and after AutoMap](../../assets/images/tiled/automap-shadows.png)

AutoMap also corrects the ends of walls and arches that stop in the middle of a room. Look over the map afterwards, and
use Ctrl+Z to take it all back.

If nothing happens:

| Cause | What to do |
| --- | --- |
| The floor is empty | Place floor tiles. The rules look for the plain floor tile, and an empty cell isn't one, even though the game turns it into floor |
| The arches or the floor are a variation | Use the plain version first and run AutoMap. Put the variations in afterwards |
| The layer has another name | Name it "Tile Layer 1" |
| The level type has no rules | There are rules for the town, the cathedral, hell and the crypt. In the catacombs, the caves and the hive, pick the tiles with a shadow yourself |
| The rules aren't loaded | Open the map from the project, and check the rules in Project > [Project Properties](../../getting-started/mod-setup.md#setting-up-the-tiled-kit) |

## Making your own

Anything you have drawn can become a stamp. The cathedral has none for a door, so make one from the door between the
rooms:

1. Pick the Stamp Brush (B).
2. Hold the right mouse button on the wall on one side of the door, drag to the other side and release. The three tiles
    now hang on the mouse.
3. Click Add New Stamp, the first button at the bottom of the Tile Stamps view.
4. Type a name, such as `Door H`, and press Enter.

![Picking up the door, the new stamp in the list and placing it](../../assets/images/tiled/own-stamp.png)

The stamp is saved as a file in the folder the view is showing, so it is there the next time and you can share it.

The other buttons work on the stamp that is selected:

- **Add Variation** adds what is on the mouse as another version of the stamp. Click the stamp first, then pick up the
    tiles in the map, then click the button. Use pieces of the same size.
- **Duplicate** makes a copy to change.
- **Delete** removes the stamp and its file, also one of the kit.

## Next

Continue with [Monsters and Objects](monsters-and-objects.md) to fill the rooms.
