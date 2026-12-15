# Sprite Shadows

The game doesn't draw shadows. Every hero, monster, towner and most objects carry their shadow in their own frames,
as black pixels under the body. A new sprite needs the same shadow, or it will look like it floats.

![The warrior's frame as stored, its body alone, and its whole shadow under an outline of the body](../../assets/images/sprites/shadow-parts.png)

1. The first frame of the warrior standing in town (`plrgfx/warrior/wln/wlnst.cl2`), as the file stores it.
2. The same frame without its black pixels: the body alone.
3. The whole shadow, worked out from the body with the formula below, under an outline of the body. The red line is
    the ground line. Where the body covers the shadow, the frame keeps only the body, so the shadow in 1 is
    the part of 3 that sticks out.

## How the shadow is made

The shadow is the sprite's own outline, squashed to a third of its height and sheared to the left, then filled
with black. The body is drawn over it. Only the part of the body above the ground line casts a shadow.

Take the ground line as row `B` of the frame, with rows counted down from the top. A pixel at column `x` and row `y`
is `h = B - y` rows above the ground. As a matrix, its shadow falls at:

```
[ x' ]   [ 1  -1/4 ] [ x ]
[ h' ] = [ 0   1/3 ] [ h ]        y' = B - 2 - h'
```

The original art rounds twice, so the matrix can be off by a pixel. This integer version matches the game's art
pixel for pixel. Both divisions round down:

```c
int v  = (B - y) / 3;      // three rows of the body make one row of shadow
int ys = B - 2 - v;        // the shadow starts two rows above the ground line
int xs = x - (3 * v) / 4;  // and moves left 3 pixels for every 4 rows
shadow[ys][xs] = BLACK;    // then the body is drawn on top
```

For example, with the ground line at row 86, a pixel of the head at column 50, row 20 is 66 rows up. `v` is 22, so
its shadow pixel is at column 50 - 16 = 34, row 86 - 2 - 22 = 62.

## The ground line

The ground line is where the feet stand. Which row that is depends on the sprite:

| Ground line | Used by |
| --- | --- |
| The lowest row of the first frame | Heroes, most monsters, towners, barrels, levers, sarcophagi |
| The lowest row of each frame | The golem, chests, books, some animations of Diablo, the mage, the snake and the mega demon, and nearly all Hellfire art |
| The lowest row of the first frame, plus a few rows | Flying monsters, whose shadow is on the ground below them: 15 rows for the bat, 11 for the gargoyle |
| None | A few graphics have no shadow: two kinds of door, the bookcase, the trap hole and the mushroom patch |

With the first frame's ground line, the shadow stays still while the body moves. Use it for anything that stands in
one place. With each frame's own ground line, the shadow follows the body. Use it for something that jumps or moves
up and down. For a sprite with several directions, every direction takes the ground line from its own first frame.

## The color

The shadow is palette index 0, the black that every palette keeps at 0 (see [Color 0](../palettes/the-palette.md#color-0)).
Use pure black (0, 0, 0) in your images. When you import them, black becomes index 0 because it is the first black in
the palette.

The game can't tell a shadow pixel from a black pixel of the body: the dark boots of the warrior above are in the
third picture too. That doesn't matter to the game, as both are drawn black. It only matters if you want to take a
shadow off: for that, keep a copy of your frames without the shadow.

## Adding the shadow to a new sprite

1. Draw or render your frames without a shadow, on a transparent background, with the feet at the same height in
    every frame.
2. Export them as PNG, one image per frame (see [Exporting](../../getting-started/exporting.md)), or start from your
    own folder of PNG frames. Frames sorted by name must be in the order of the animation.
3. Run the script below on the folder. It needs Python and [Pillow](https://pypi.org/project/pillow/)
    (`pip install pillow`):

    ```sh
    python add_shadow.py frames/ shadowed/
    # the ground line of each frame, for something that jumps
    python add_shadow.py frames/ shadowed/ each
    # 15 rows below the body, for something that flies
    python add_shadow.py frames/ shadowed/ first 15
    ```

    For a sprite with several directions, run it once per direction, with the frames of each direction in their
    own folder.

4. Import the frames from `shadowed/` with File > Import, with the palette the sprite is shown with.

```python
"""Draws the Diablo shadow into a folder of PNG frames, like the game's own art.

usage: python add_shadow.py <frames folder> <output folder> [first|each] [extra rows]
"""
import sys
from pathlib import Path

from PIL import Image

src, dst = Path(sys.argv[1]), Path(sys.argv[2])
rule = sys.argv[3] if len(sys.argv) > 3 else "first"  # where the ground line comes from
extra = int(sys.argv[4]) if len(sys.argv) > 4 else 0  # rows below the body, for flying monsters
dst.mkdir(parents=True, exist_ok=True)


def opaque(img):
    alpha = img.getchannel("A").load()
    w, h = img.size
    return [(x, y) for y in range(h) for x in range(w) if alpha[x, y] >= 128]


files = sorted(src.glob("*.png"))
frames = [Image.open(f).convert("RGBA") for f in files]
ground = max(y for _, y in opaque(frames[0])) + extra

for path, img in zip(files, frames):
    body = opaque(img)
    if rule == "each":
        ground = max(y for _, y in body) + extra
    out = Image.new("RGBA", img.size, (0, 0, 0, 0))
    for x, y in body:
        if y > ground:
            continue  # below the ground line: no shadow
        v = (ground - y) // 3  # three rows of the body make one row of shadow
        xs, ys = x - (3 * v) // 4, ground - 2 - v  # sheared to the left
        if 0 <= xs < img.width and 0 <= ys < img.height:
            out.putpixel((xs, ys), (0, 0, 0, 255))
    out.alpha_composite(img)  # the body is drawn over its shadow
    out.save(dst / path.name)
```

The shadow reaches up to a third of the sprite's height to the left of the body. Leave room for it in the frame,
or it is cut off at the left edge.

## How well it matches

Gleb Mazovetskiy worked out the shadow from the game's art in
[Diablo sprite shadows](https://glebm.github.io/share-glebm-com/diablo_sprite_shadows.html), building on an earlier
estimate in [DevilutionX issue #8718](https://github.com/diasurgical/DevilutionX/issues/8718). It reproduces 99.77%
of the frames that have a shadow, every frame of the Hellfire monk, and all but 2 of the 765 files of the original
heroes. The exceptions are small: a few stray pixels on Wirt and on some of the warrior's town animations, and some
of Na-Krul's animations.
