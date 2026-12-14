# Tileset Properties

Besides how they look, the parts of a tileset tell the game how to treat them: whether a subtile can be walked on,
how a megatile is drawn on the automap, and how a frame is stored and drawn. Read
[How Tilesets Work](how-tilesets-work.md) first for what frames, subtiles and megatiles are.

The properties are in the three tabs under the view of the main window, one for the current megatile, tile (subtile)
and frame. Go to a part with its row of buttons, or type its number, and check or pick its properties in its tab.
They are written with the rest of the tileset when you save: the subtile flags to the SOL, the automap to the AMP and
the frame encodings to the MIN. Undo doesn't cover them, so close without saving to discard changes.

Properties belong to the number of a subtile or megatile, so they apply everywhere it is used: all the places a
subtile is used in megatiles, and all the places a megatile is placed in a level.

## Subtile flags

![The flags of subtile 3 of the cathedral, a wall that can hold a trap](../../assets/images/tilesets/tile-properties.png#only-light)
![The flags of subtile 3 of the cathedral, a wall that can hold a trap](../../assets/images/tilesets/tile-properties-dark.png#only-dark)

The Tile properties tab holds the flags of the current subtile, stored in the SOL. A subtile is one square of the
dungeon, so they decide what happens on that square.

- **Solid**: players and monsters can't walk onto it, and items and objects aren't put on it. Set it on walls,
    pillars and everything else the player can't walk through.
- **Block light**: light and sight stop at it. The light of the player and of torches doesn't reach past it, what is
    behind it stays dark, and it isn't revealed on the automap until the player sees it. Set it on walls; leave it off
    grates and fences the player can look through.
- **Block missile**: arrows and spells stop at it, and monsters can't shoot through it. Set it on walls; leave it off
    things that are only in the way, such as low rubble.
- **Transparent**: the subtile is drawn see-through when the player is in the room it belongs to or can see into it,
    so the walls in front of the player don't hide the player. Set it on walls that can stand between the player and
    the camera.
- **Left masked** and **Right masked**: how much of the lowest frames of a see-through wall is see-through, see
    [See-through walls](#see-through-walls). Set Left masked on walls along the top-left edge of a megatile, and Right
    masked on walls along the top-right edge.
- **Allow trap**: the game may put an arrow trap in this wall, which shoots at the player who opens a door, chest
    or sarcophagus or pulls a lever in line with it. The shrine and library rooms also look for these walls to put
    their shrine or bookcase against. Set it on plain stretches of wall that face a room; the cathedral, the catacombs
    and the crypt use it.

DevilutionX draws a subtile that is neither solid nor blocks missiles as floor: its lowest two frames first, under
everything else, as the two halves of the floor diamond. Every other subtile is drawn as a wall, over the floor and in
turn with the characters that stand in front of and behind it. So a wall needs at least one of the two flags, or its
lowest frames are cut down to the floor diamond.

A debug build of DevilutionX shows the flags of each square of the level: open its console with `` ` `` and enter
`dev.display.tileData("solid")` (solid, block light and block missile), `"transparent"` (transparent, left and right
masked) or `"trap"`. Each square shows the flags as a sum of 1, 2 and 4, in that order.

## Automap

![The automap of megatile 25 of the cathedral, a wall with a door](../../assets/images/tilesets/megatile-properties.png#only-light)
![The automap of megatile 25 of the cathedral, a wall with a door](../../assets/images/tilesets/megatile-properties-dark.png#only-dark)

The automap is drawn from the megatiles of the level, one square of the map for each, and the MegaTile properties tab
holds how the current megatile is drawn there, stored in the AMP. The walls of a megatile stand on its two top edges:
the top-left edge is what the automap calls *vertical* and the top-right edge *horizontal*.

The **automap type** is the shape that is drawn:

| Type | Drawn as |
| --- | --- |
| None | Nothing. Floor, and anything without walls. |
| Pillar | A diamond. A pillar or another obstacle that stands on its own. |
| Vertical wall | A line along the top-left edge. |
| Horizontal wall | A line along the top-right edge. |
| Wall intersection | Both lines, for walls that meet at the top corner. |
| Vertical wall ending | As a vertical wall, for the end of one. |
| Horizontal wall ending | As a horizontal wall, for the end of one. |
| Corner | Nothing of its own. The outer corner of two walls that go on in the megatiles next to it, whose lines meet there. |
| Wall intersection (west), Wall intersection (east), Horizontal wall (backside), Vertical wall (backside), Wall intersection (south) | The walls of the caves and the nest, which stand on the lower edges of a megatile and are drawn with the dirt behind them. |

The **automap flags** add details:

- **Door**, **Arch** and **Grate**, for Vertical and Horizontal: the wall on that edge has a door, an open arch or a
    grate in it, and the automap draws it that way instead of a plain wall.
- **Dirt**: dotted ground, as the automap draws the rough ground outside the walls of the cathedral.
- **Stairs**: stairs are drawn on the megatile.

Look at the AMP of a level of the game that looks like yours for how its megatiles are set up: go to the megatile that
has the same walls as yours and copy its type and flags. For the walls of the cathedral, megatile 1 is a vertical
wall, 2 a horizontal wall, 4 a wall intersection and 25 a vertical wall with a door.

DevilutionX draws a few more shapes than the AMP can hold, such as the lava, rivers and bridges of the caves and the
nest, and it sets those for the megatiles of the game by their numbers.

## Frame encoding

![The encoding of frame 11 of the cathedral, the lowest left frame of a wall](../../assets/images/tilesets/frame-properties.png#only-light)
![The encoding of frame 11 of the cathedral, the lowest left frame of a wall](../../assets/images/tilesets/frame-properties-dark.png#only-dark)

The game stores and draws the frames of a tileset in one of six shapes, and the Frame properties tab holds the
**encoding** of the current frame, stored in the MIN with each subtile that uses it.

![The six encodings: square, transparent square, left triangle, right triangle, left trapezoid and right trapezoid](../../assets/images/tilesets/frame-encodings.png)

From left to right, with frames of the cathedral:

- **Square**: all 32×32 pixels, none transparent. Wall and floor that covers the whole frame.
- **Transparent square**: any pixel may be transparent. For anything that doesn't fit the other shapes: the edges of
    pillars and arches, and things that stick up from the floor, such as rubble, bones or grass.
- **Left triangle** and **Right triangle**: the left and right half of the floor diamond, everything above it
    transparent. The lowest two frames of a floor subtile.
- **Left trapezoid** and **Right trapezoid**: a triangle of floor in the lower half and a full upper half. The lowest
    frame of a wall, where it stands on the floor.

Only the pixels inside the shape are stored, so pixels outside it are lost and the inside can't have holes. The tab
shows in red when the frame doesn't fit its encoding, with the first pixel that is wrong, and suggests a tighter
encoding in green for a transparent square that fits one.

The tool picks the encoding of a frame from its pixels whenever it gets new pixels: when a sheet is imported, and when
frames are added or replaced. Tileset > Optimize Frames picks it again for all frames, e.g. after editing them in
another program. Picking one by hand is rarely needed.

### Floor frames

DevilutionX draws the lowest two frames of a floor subtile as the two triangles of the floor diamond. A transparent
square there is split: its triangle is drawn as floor, and the rest, such as the blades of grass that stand above the
diamond, is drawn later like a wall, over the characters behind it. Use triangles for flat floor, and transparent
squares only where something sticks up from it.

### See-through walls

When a wall with the Transparent flag is see-through, its frames above the lowest row are see-through whole. The
lowest row is where the wall meets the floor, and the floor has to stay solid:

- Triangles are floor and stay solid; squares are see-through.
- A trapezoid or transparent square stays solid, unless the subtile is masked on that side: Left masked for the left
    frame, Right masked for the right one. Then its upper half is see-through, apart from a triangle along the
    outer edge, and its lower half stays solid.

So a wall along the top-left edge, whose lowest left frame is a left trapezoid, needs Left masked for its foot to
turn see-through with the rest of it.

## Keeping the properties

A tileset imported from a sheet as a new tileset starts without any properties, and you set them as above. Tileset >
Update from Sheet, and `--til` on the command line, keep the properties of the tileset they update, as they keep its
numbers (see [Creating a Tileset](creating-a-tileset.md#replacing-a-tileset-of-the-game)).

The game expects its own subtiles and megatiles at their numbers, and DevilutionX even corrects a few flags of the
tilesets of the game by subtile number when it loads them, such as arches of the cathedral that didn't block light.
When you replace a tileset of the game, keep the numbers and the properties that go with them.
