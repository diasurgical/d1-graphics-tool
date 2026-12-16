# Fake Sprite Shadows

The game doesn't draw shadows. Heroes, monsters, towners and most objects carry a shadow in their own frames, as
black pixels next to the body. In the original art it isn't a real shadow: it is the outline of the sprite, flattened
and slanted to the left. This guide adds the same fake shadow to sprites of your own, so they match the ones of the
game.

Use it for frames that have no shadow to begin with, such as drawn or repainted ones. If you render a 3D model, the
renderer can [cast a proper shadow](../3d-rendering/camera-and-light.md#transparency-and-shadows) from the shape of
the model and a light, and you don't need this.

![The warrior's frame as stored, its body alone, and its whole shadow under an outline of the body](../../assets/images/sprites/shadow-parts.png)

1. The first frame of the warrior standing in town (`plrgfx/warrior/wln/wlnst.cl2`), as the file stores it.
2. The body alone.
3. The whole fake shadow under an outline of the body. The red line is the ground line. The body is drawn over the
    shadow, so only the part that sticks out is left in the frame.

## Adding the shadow

1. Draw your frames without a shadow, on a transparent background, with the feet at the same height in every frame.
    Leave room on the left: the shadow reaches a quarter of the sprite's height past the body, and is cut off at the
    edge of the frame.

    Don't start from frames [exported](../../getting-started/exporting.md) from the game without removing their
    shadow first. The script would take it for a part of the body and give it a shadow too.

2. Save them as PNG in one folder, one image per frame, numbered in the order of the animation. For a sprite with
    several directions, number all the frames of the first direction, then those of the second, and so on.

3. Save the [script](#the-script) below as `add_shadow.py` and run it on the folder. It needs Python and
    [Pillow](https://pypi.org/project/pillow/) (`pip install pillow`):

    ```sh
    python add_shadow.py frames/ shadowed/
    # a sprite with 8 directions
    python add_shadow.py --groups 8 frames/ shadowed/
    ```

4. Make the sprite from the new frames on the [command line](../../reference/command-line.md). Without `--palette`
    it only uses the [shared colors](../palettes/the-palette.md#the-built-in-palette), which look the same on every
    level:

    ```sh
    D1GraphicsTool convert shadowed/ towner.cel
    D1GraphicsTool convert --groups 8 shadowed/ monster.cl2
    ```

    To change a few frames of a sprite that is open in the tool, use Edit > Frame > Replace instead.

## The ground line

The ground line is the row the feet stand on. The script takes it from the lowest pixel of the body, which fits
anything that stands or walks. Two options cover the rest:

| Sprite | Ground line | Option |
| --- | --- | --- |
| Heroes, most monsters, towners, barrels | Lowest row of the first frame of each direction | |
| The golem, chests, books, most Hellfire art | Lowest row of each frame | `--each` |
| Flying monsters | Some rows below the first frame: 40 for the bat, 28 for the gargoyle | `--height 40` |

With the first frame's ground line, the shadow stays on the ground while the body moves, for example when a foot is
lifted. With `--each`, the shadow follows the lowest part of the body.

A few graphics of the game have no shadow: two kinds of door, the bookcase, the trap hole and the mushroom patch.

## The color

The shadow is palette index 0, the black of [every palette](../palettes/the-palette.md#color-0). Pure black (0, 0, 0)
in an image becomes index 0 when you convert it.

The game draws the shadow like any other pixel. It can't tell it from black in the body, and neither can you once
they are in the same frame, so keep a copy of your frames without the shadow.

## The script

```python
"""Draw a fake shadow into a folder of PNG frames, like the one in the game's own art.

usage: python add_shadow.py [--groups N] [--each] [--height ROWS] <frames folder> <output folder>
"""
import argparse
import re
from pathlib import Path

from PIL import Image

parser = argparse.ArgumentParser()
parser.add_argument("frames", type=Path)
parser.add_argument("output", type=Path)
parser.add_argument("--groups", type=int, default=1, help="number of directions")
parser.add_argument("--each", action="store_true", help="take the ground line from each frame")
parser.add_argument("--height", type=int, default=0, help="rows between the body and the ground, for flying monsters")
args = parser.parse_args()


def body_pixels(img):
    alpha = img.getchannel("A").load()
    return [(x, y) for y in range(img.height) for x in range(img.width) if alpha[x, y] >= 128]


def natural(path):  # frame2 before frame10
    return [int(part) if part.isdigit() else part for part in re.split(r"(\d+)", path.name)]


files = sorted(args.frames.glob("*.png"), key=natural)
if not files or len(files) % args.groups:
    parser.error(f"{len(files)} frames can't be split into {args.groups} groups")
args.output.mkdir(parents=True, exist_ok=True)
group_size = len(files) // args.groups

for i, path in enumerate(files):
    img = Image.open(path).convert("RGBA")
    body = body_pixels(img)
    if args.each or i % group_size == 0:
        ground = max((y for _, y in body), default=0) + args.height
    out = Image.new("RGBA", img.size)
    for x, y in body:
        if y > ground:
            continue  # below the ground line: no shadow
        row = (ground - y) // 3  # three rows of the body make one row of shadow
        shadow_x = x - row * 3 // 4  # slanted to the left
        shadow_y = ground - 2 - row  # starts two rows above the ground line
        if shadow_x >= 0 and shadow_y >= 0:
            out.putpixel((shadow_x, shadow_y), (0, 0, 0, 255))
    out.alpha_composite(img)  # the body is drawn over its shadow
    out.save(args.output / path.name)
```

## How close it is

Gleb Mazovetskiy worked out the formula from the game's art in
[Diablo sprite shadows](https://glebm.github.io/share-glebm-com/diablo_sprite_shadows.html), building on an earlier
estimate in [DevilutionX issue #8718](https://github.com/diasurgical/DevilutionX/issues/8718). It matches 99.77% of
the game's frames with a shadow pixel for pixel. The few that differ, such as Wirt and some of the warrior's
animations in town, are off by a handful of pixels.
