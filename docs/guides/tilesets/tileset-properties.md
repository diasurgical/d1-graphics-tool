# Tileset Properties

Use the three tabs below the tileset view to edit [subtiles, megatiles and frames](how-tilesets-work.md). Select a
part with the navigation buttons or enter its number. A change to a numbered entry affects every place that uses it.

| Tab | What it controls | Saved in |
| --- | --- | --- |
| Tile properties | Movement, light and other subtile flags | SOL |
| MegaTile properties | Automap symbols | AMP |
| Frame properties | Frame encoding | MIN |

Save the tileset to keep your changes. Undo doesn't cover property edits. To discard them, close the file without
saving.

## Subtile flags

![The flags of subtile 3 of the cathedral, a wall that can hold a trap](../../assets/images/tilesets/tile-properties.png#only-light)
![The flags of subtile 3 of the cathedral, a wall that can hold a trap](../../assets/images/tilesets/tile-properties-dark.png#only-dark)

Each subtile covers one dungeon square. In Tile properties, set the flags that describe what happens on that square.

| Flag | Effect | When to use it |
| --- | --- | --- |
| Solid | Blocks players and monsters and prevents item and object placement. | Walls, pillars and other obstacles.
|
| Block light | Stops light and sight. The area behind it stays dark and hidden on the automap until seen. | Opaque
walls. Leave clear for grates and fences you can see through. |
| Block missile | Stops projectiles and spells. | Walls. Leave clear for low rubble. |
| Transparent | Makes the wall see-through when the player enters or can see into its room. | Walls that could hide
the player from the camera. |
| Left masked | Controls [transparency](#see-through-walls) in the bottom-left frame. | Walls along the top-left
edge of a megatile. |
| Right masked | Controls transparency in the bottom-right frame. | Walls along the top-right edge of a megatile. |
| Allow trap | Marks eligible walls for traps, shrines and bookcases. | Plain walls facing a room in the cathedral,
catacombs or crypt. |

DevilutionX treats a subtile as floor when both Solid and Block missile are clear. It draws the bottom two frames
first, clipping them to the floor diamond. Set at least one of these flags on a wall so its base draws in full and
the wall overlaps characters correctly.

In a debug build of DevilutionX, press the backtick key to open the console. Enter `dev.display.tileData("solid")`
to see the flags for each square. Replace `"solid"` with `"transparent"` or `"trap"` for the other groups.

| Argument | 1 | 2 | 4 |
| --- | --- | --- | --- |
| `"solid"` | Solid | Block light | Block missile |
| `"transparent"` | Transparent | Left masked | Right masked |
| `"trap"` | Allow trap | | |

The displayed value is the sum of the active flags. For example, 5 in the solid group means Solid and Block missile
are set.

## Automap

![The automap of megatile 25 of the cathedral, a wall with a door](../../assets/images/tilesets/megatile-properties.png#only-light)
![The automap of megatile 25 of the cathedral, a wall with a door](../../assets/images/tilesets/megatile-properties-dark.png#only-dark)

Each megatile occupies one square on the automap. In MegaTile properties, choose the shape that matches the walls.
Vertical means the top-left edge and horizontal means the top-right edge.

| Type | Automap symbol |
| --- | --- |
| None | Blank space for floor or open ground. |
| Pillar | A diamond for a freestanding obstacle. |
| Vertical wall | A line along the top-left edge. |
| Horizontal wall | A line along the top-right edge. |
| Wall intersection | Two lines meeting at the top corner. |
| Vertical wall ending | A vertical line at the end of a wall. |
| Horizontal wall ending | A horizontal line at the end of a wall. |
| Corner | No symbol. The lines from neighboring megatiles meet here. |
| Wall intersection (west), Wall intersection (east), Horizontal wall (backside), Vertical wall (backside), Wall
intersection (south) | Lower-edge walls with dirt behind them in the caves and nest. |

Use the Vertical or Horizontal flags to add a Door, Arch or Grate to the corresponding edge. Dirt adds dotted
ground, as seen outside the cathedral walls. Stairs adds a stair symbol.

To find a matching combination, inspect a similar megatile in an original tileset. In the cathedral, megatile 1 has
a vertical wall, 2 a horizontal wall, 4 an intersection and 25 a vertical wall with a door.

DevilutionX assigns some symbols by megatile number because the AMP format can't store them. These include lava,
rivers and bridges in the caves and nest.

## Frame encoding

![The encoding of frame 11 of the cathedral, the lowest left frame of a wall](../../assets/images/tilesets/frame-properties.png#only-light)
![The encoding of frame 11 of the cathedral, the lowest left frame of a wall](../../assets/images/tilesets/frame-properties-dark.png#only-dark)

The Frame properties tab shows how the game stores and draws the current frame. The MIN records the encoding in each
subtile that uses the frame.

![The six encodings: square, transparent square, left triangle, right triangle, left trapezoid and right trapezoid](../../assets/images/tilesets/frame-encodings.png)

The cathedral examples show the six encodings from left to right.

| Encoding | Shape and use |
| --- | --- |
| Square | An opaque 32×32 block of wall or floor. |
| Transparent square | Any outline or holes, such as a pillar edge, arch, rubble or grass. |
| Left triangle, Right triangle | The two halves of a floor diamond, with transparent space above. |
| Left trapezoid, Right trapezoid | A floor triangle with a solid upper half, used where a wall meets the floor. |

Only a transparent square allows holes inside the shape. The other encodings discard pixels outside their outline. A
red warning identifies the first pixel that doesn't fit. A green suggestion means a transparent square fits a more
compact encoding.

The tool chooses an encoding when you import a sheet or add or replace a frame. After editing frames elsewhere,
choose Tileset > Optimize Frames to check the entire tileset again.

### Floor frames

Use triangles for the two bottom frames of a flat floor. If grass or another detail extends above the diamond, use a
transparent square. DevilutionX draws the triangular floor area first, then draws the rest over characters standing
behind it.

### See-through walls

When a Transparent wall fades, every frame above the bottom row fades in full. At the base of the wall, the encoding
determines which pixels stay opaque.

- Triangles stay opaque because they form the floor.
- Squares fade in full.
- Trapezoids and transparent squares stay opaque unless the corresponding mask is set. With the mask, the upper half
  fades except for a triangle along the outer edge. The lower half stays opaque.

For example, a wall along the top-left edge often has a left trapezoid at its base. Set Left masked to let the upper
part of that frame fade with the wall.

For a custom map, [draw the rooms](../levels/rooms.md) so the game knows which walls to fade.

## Keeping the properties

A new sheet import starts with empty subtile flags and automap data. To repaint an existing tileset and keep those
settings, use [Tileset > Update from Sheet](updating-from-a-sheet.md) or specify `--til` on the command line.

Keep the original subtile and megatile numbers when replacing a game tileset. DevilutionX corrects some flags by
subtile number during loading, including the Block light flag on certain cathedral arches.
