# Special Frames

Diablo stores doorway arches and treetops in a second CEL so it can draw them in front of characters. If you repaint
a [tileset](how-tilesets-work.md), check these overlays against the new artwork.

## Why they are separate

The game draws a level from back to front, one square at a time. On each square it draws the floor and wall first,
then characters, monsters and objects. Drawing the arch last lets the player walk under it.

![Subtile 12 of the cathedral, special frame 1, and the two together](../../assets/images/tilesets/special-frame-parts.png)

Cathedral subtile 12 contains just the floor. Frame 1 of `l1s.cel` supplies the arch. The last image shows how they
fit together with room for the player between the two layers.

Dungeon arches share the lighting of the square below them and turn see-through with the surrounding walls. In town,
the game waits one extra row before drawing treetops so they cover the player when entering or leaving the shade.
Town has no dynamic lighting.

## Which levels have them

| Level | Special CEL | Frames |
| --- | --- | --- |
| Town | `levels/towndata/towns.cel` | 18 tree tops |
| Cathedral | `levels/l1data/l1s.cel` | 8 arches |
| Catacombs | `levels/l2data/l2s.cel` | 6 arches |
| Crypt (Hellfire) | `nlevels/l5data/l5s.cel` in `hellfire.mpq` | 2 arches |

Each special frame is 64 pixels wide, the width of one subtile. The caves, Hell and the nest have no special frames.

## Which subtiles get them

The game code assigns special frames by subtile number. In the cathedral, frame 1 covers subtile 12 and several
others. Frame 2 covers subtile 11. Keep the original numbers to keep the arches in place. New subtiles have no
assigned frame.

Some catacomb arches extend over passages on neighboring subtiles. Opening a door also changes the overlay. The game
draws frame 7 or 8 over an open cathedral doorway and frame 5 or 6 in the catacombs.

The tool uses the assignments in its [game data](../../reference/game-data.md) when [exporting
megatiles](#drawing-them-in-exports).

## Previewing special frames

Choose [File > Open](../../getting-started/opening-files.md) and select the special CEL, for example
`levels/l1data/l1s.cel`. The file opens as a sprite with the level palette. Step through its frames to find the arch
you want.

![The first special frame of the cathedral in the main window](../../assets/images/tilesets/special-cel.png#only-light)
![The first special frame of the cathedral in the main window](../../assets/images/tilesets/special-cel-dark.png#only-dark)

The bottom of each frame lines up with the bottom of its subtile. Empty rows at the top don't affect placement.
Cathedral arches are 160 pixels high and town treetops are 224 pixels high.

## Changing them with a tileset

The tileset and special frames share the [level palette](creating-a-tileset.md#choosing-the-colors). If you change
the palette, the original arches may pick up the wrong colors.

![Cathedral walls with the original arches on the left and matching arches on the right](../../assets/images/tilesets/special-frames-recolored.png)

On the left, cathedral megatiles 5 and 9 still use the original arch indices with a new palette. On the right, the
arches have been recolored to match the walls.

1. Open the special CEL with the original level palette. Choose [File > Export](../../getting-started/exporting.md)
   and set Format to PNG, File(s) to One, Type to Frame and Placement to One line. This places all frames side by
   side.
2. Paint with the same [color ramps](how-tilesets-work.md#colors) as the new walls. Keep the sheet dimensions, frame
   order and position of each arch unchanged so the edges line up. Pixels below 50% opacity become transparent.
3. Choose File > Import > Sprite Sheet. Enter the original frame count and select the new tileset palette.
4. Save the CEL beside the tileset. For example, save `mymod/levels/l1data/l1s.cel` beside
   `mymod/levels/l1data/l1.cel`.

![The Import dialog with the recolored arches and the palette of the new tileset](../../assets/images/tilesets/import-specials.png#only-light)
![The Import dialog with the recolored arches and the palette of the new tileset](../../assets/images/tilesets/import-specials-dark.png#only-dark)

To replace just one frame, right-click it in the [main window](../../getting-started/main-window.md) and select the
replacement image.

On the [command line](../../reference/command-line.md), run the first command to export the arches. Edit the PNG
before running the second command.

```sh
# the special frames of the cathedral to a sheet
D1GraphicsTool convert -p levels/l1data/l1_1.pal levels/l1data/l1s.cel l1s.png
# the edited sheet back to a CEL, with the palette of the new tileset
D1GraphicsTool convert -p mymod/levels/l1data/l1.pal -f 8 l1s.png mymod/levels/l1data/l1s.cel
```

## Drawing them in exports

To check the fit between an arch and a wall, [export a 2.5D
MegaTile](../../getting-started/exporting.md#special-frames). Check Special frames and select the special CEL. The
tool fills in the path automatically if the file is beside the tileset. A flat sheet contains only the stored
subtiles, so it leaves out overlays.

On the command line, use `--isometric` with `--specials`.

```sh
D1GraphicsTool convert -p mymod/levels/l1data/l1.pal mymod/levels/l1data/l1.cel l1.png --isometric --specials mymod/levels/l1data/l1s.cel
```

Tools > Export Tiled Tilesets always includes available special frames and uses your mod's copies when present.

The tool recognizes `town`, `l1`, `l2` and `l5` by filename. For other names or custom assignments, select a Special
map (`--specials-map` on the command line). Put one `<subtile> <frame>` pair on each line. See the [map
format](../../reference/command-line.md#special-frames) or define the assignments in your mod's [game
data](../../reference/game-data.md).

Exports show closed doors, so you won't see the overlays for open doorways. They also omit arches that would fall on
a neighboring megatile.
