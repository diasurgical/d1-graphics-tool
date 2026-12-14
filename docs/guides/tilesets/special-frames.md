# Special Frames

The arches of the doorways in the dungeons and the tops of the trees in town are not part of the tileset itself, but
frames of a second CEL that the game draws over some subtiles. This guide shows where they are used, how to change
them along with a tileset, and how to draw them into exported tiles. Read [How Tilesets Work](how-tilesets-work.md)
first for what frames, subtiles and megatiles are.

## Why they are separate

The game draws a level square by square from the back to the front, and the characters, monsters and objects that
stand on a square are drawn with it, after its floor and wall. An arch over a doorway is part of the wall, but it has
to be in front of the player who walks through it. So the arch is left out of the subtile, and the game draws it as a
special frame after everything that stands on the square:

![Subtile 12 of the cathedral, special frame 1, and the two together](../../assets/images/tilesets/special-frame-parts.png)

Above is subtile 12 of the cathedral: just floor, the square under the arch. Next to it is the first frame of
`l1s.cel`, the arch, and the two together as the game draws them, with the player in between.

- In the dungeons, a special frame is lit like the square it is drawn over, and turns see-through along with the walls
    around it when the player is behind them.
- In town, the tree tops are drawn one row of squares later, so that a tree top still covers the player who walks in
    under it or out from under it. The town isn't lit.

## Which levels have them

| Level | Special CEL | Frames |
| --- | --- | --- |
| Town | `levels/towndata/towns.cel` | 18 tree tops |
| Cathedral | `levels/l1data/l1s.cel` | 8 arches |
| Catacombs | `levels/l2data/l2s.cel` | 6 arches |
| Crypt (Hellfire) | `nlevels/l5data/l5s.cel` in `hellfire.mpq` | 2 arches |

The caves, hell and the nest have none. The frames are 64 pixels wide, as wide as a subtile.

## Which subtiles get them

Which subtile gets which special frame is fixed in the code of the game, by the numbers of the subtiles: in the
cathedral, frame 1 goes over subtile 12 (and a few others) and frame 2 over subtile 11. A tileset that keeps the
numbers of the game's subtiles keeps its arches in the same places; a new subtile doesn't get one, as the game doesn't
know it. A few arches of the catacombs are drawn over the subtiles next to the one that has them, over the passages.

Doors use them too: when a door of the cathedral opens, the game puts frame 7 or 8 over the doorway (5 or 6 in the
catacombs), as the open door no longer covers it.

The tool has the same list in its [game data](../../reference/game-data.md), which the exports use to draw the special
frames in, see [Drawing them in exports](#drawing-them-in-exports).

## Looking at them

A special CEL is an ordinary sprite: open it with File > Open (e.g. `levels/l1data/l1s.cel`, see
[Opening Files](../../getting-started/opening-files.md)), and step through its frames. It is selected with the palette
of its level, as the tileset is.

![The first special frame of the cathedral in the main window](../../assets/images/tilesets/special-cel.png#only-light)
![The first special frame of the cathedral in the main window](../../assets/images/tilesets/special-cel-dark.png#only-dark)

The frames are drawn with their bottom on the bottom of the subtile, so the empty rows at the top of a frame don't
matter. The arches of the cathedral are as tall as its subtiles (160 pixels), the tree tops of the town 224 pixels.

## Changing them with a tileset

The special frames are drawn with the palette of the level, the same as the tileset, so they go with it: a tileset in
new colors, or with a palette of its own, needs its special frames changed the same way, or they don't fit.

![A recolored cathedral with the arches of the game, and with its arches recolored too](../../assets/images/tilesets/special-frames-recolored.png)

On the left, megatiles 5 and 9 of a recolored cathedral with a palette of its own (see
[Creating a Tileset](creating-a-tileset.md#choosing-the-colors)), with the arches of the game: their colors are numbers
into the palette of the game, so they come out wrong. On the right, with the arches recolored the same way and saved
with the palette of the new tileset.

1. Open the special CEL with the palette of the level and use File > Export with Format PNG, File(s) One, Type Frame
    and Placement One line, see [Exporting](../../getting-started/exporting.md). This gives a sheet of all the frames
    side by side.
2. Paint over the sheet as over the sheet of the tileset, with the same colors: in the dungeons the special frames
    are lit along the ramps of the palette like the tileset (see [Colors](how-tilesets-work.md#colors)). Keep the size
    of the sheet and the order of the frames, and keep each arch where it is in its frame, so that it lines up with
    the wall under it. Pixels less than half opaque are transparent.
3. Use File > Import > Sprite Sheet with the number of frames of the CEL and the palette of your tileset, and save
    the sprite as a CEL next to the tileset, e.g. `mymod/levels/l1data/l1s.cel` for `mymod/levels/l1data/l1.cel`.

![The Import dialog with the recolored arches and the palette of the new tileset](../../assets/images/tilesets/import-specials.png#only-light)
![The Import dialog with the recolored arches and the palette of the new tileset](../../assets/images/tilesets/import-specials-dark.png#only-dark)

To change a single frame, right-click it in the main window and replace it with an image instead, see
[The Main Window](../../getting-started/main-window.md).

On the [command line](../../reference/command-line.md) it is the same round trip:

```sh
# the special frames of the cathedral to a sheet
D1GraphicsTool convert -p levels/l1data/l1_1.pal levels/l1data/l1s.cel l1s.png
# the edited sheet back to a CEL, with the palette of the new tileset
D1GraphicsTool convert -p mymod/levels/l1data/l1.pal -f 8 l1s.png mymod/levels/l1data/l1s.cel
```

When you change a wall in the tileset, look at the megatiles that use its arch to see that the two still meet:
export them as 2.5D megatiles with the special frames drawn in, as below.

## Drawing them in exports

A flat megatile sheet leaves the special frames out, as it holds the subtiles as they are stored, and the frames
can't be painted on it. The 2.5D MegaTile export draws them in when **Special frames** is ticked, with the special CEL
selected (it's filled in when it is next to the tileset), see
[Exporting](../../getting-started/exporting.md#special-frames). The command line does the same with `--specials`:

```sh
D1GraphicsTool convert -p mymod/levels/l1data/l1.pal mymod/levels/l1data/l1.cel l1.png --isometric --specials mymod/levels/l1data/l1s.cel
```

Tools > Export Tiled Tilesets always draws them in, the ones of the mod when it has them, so a level looks complete
while you map it in Tiled.

The tool knows which subtiles get which frame for the tilesets of the game by their file name (`town`, `l1`, `l2` and
`l5`), as listed in the game data. For a tileset with another name, or a mod whose code puts special frames over other
subtiles, select a **Special map** (`--specials-map` on the command line): a text file with a line
`<subtile> <frame>` for each, see [Special frames](../../reference/command-line.md#special-frames) for its format.
A mod can also list them in its own game data, see [Game Data](../../reference/game-data.md).

The export shows the doors closed, so the frames that the game draws over open doors are not in it. Arches that the
game draws over a subtile of a neighbouring megatile are left out too, as a single megatile can't show them.
