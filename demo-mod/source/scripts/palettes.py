"""Makes the palettes of the levels from the one of the tileset, l1_1.pal. Only the level colors 1-127 change.

usage: python palettes.py <mod folder>

Every ramp keeps its order from light to dark, so the light of the game still works. The dungeon picks one of l1_1 to l1_4 for
each level.
"""
import colorsys
import sys
from pathlib import Path

# The ramps of the tileset and what they are in it
WALL, SLATE, FLOOR, GOLD, GREY, WOOD, STONE, DARK = range(8)
RAMPS = [range(1, 16)] + [range(i, i + 16) for i in range(16, 128, 16)]


def change(pal, *, hue=None, shift=0, sat=1, light=1, lift=1, contrast=1, only=None, mix=1):
    """hue sets the hue (0-360), shift turns it, mix is how much of the new color is used"""
    out = bytearray(pal)
    for n, ramp in enumerate(RAMPS):
        if only is not None and n not in only:
            continue
        for i in ramp:
            rgb = [c / 255 for c in pal[i * 3:i * 3 + 3]]
            h, l, s = colorsys.rgb_to_hls(*rgb)
            h = (h if hue is None else hue / 360) + shift / 360
            l = min(max(.5 + (l ** lift * light - .5) * contrast, 0), 1)
            new = colorsys.hls_to_rgb(h % 1, l, min(s * sat, 1))
            out[i * 3:i * 3 + 3] = bytes(round(255 * min(max(a + (b - a) * mix, 0), 1)) for a, b in zip(rgb, new))
    return bytes(out)


def main(mod):
    sand = (mod / 'levels/l1data/l1_1.pal').read_bytes()
    save = {
        # cold: blue stone on a grey floor
        'l1data/l1_2': change(change(sand, hue=212, sat=.75, light=1.05), hue=205, sat=.45, only=(FLOOR, SLATE, GREY, STONE)),
        # overgrown: green walls, and a floor that stays brown
        'l1data/l1_3': change(change(sand, hue=88, sat=.8, only=(WALL, GOLD, WOOD, SLATE, DARK)), hue=70, sat=.8, only=(FLOOR, STONE, GREY), mix=.6),
        # high contrast, the values of the guide, on red brick
        'l1data/l1_4': change(change(sand, hue=12, sat=.75, only=(WALL, GOLD, WOOD)), lift=.8, contrast=1.3, sat=1.15),
        # the Poisoned Water Supply: before and after it is cleansed
        'l3data/l3pfoul': change(sand, hue=95, sat=1.1, light=.9, mix=.85),
        'l3data/l3pwater': change(sand, hue=190, sat=.8, light=1.15),
        # the workshop, a town. There is no light in it, so it can be bright
        'workshop/workshop': change(sand, lift=.85, sat=.8, light=1.1),
    }
    for name, pal in save.items():
        for ramp in RAMPS:
            shades = [sum(pal[i * 3:i * 3 + 3]) for i in ramp]
            assert shades == sorted(shades, reverse=True), f'{name}: a ramp gets brighter again'
        assert pal[:3] == bytes(3) and pal[384:] == sand[384:]
        path = mod / 'levels' / (name + '.pal')
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(pal)


if __name__ == '__main__':
    main(Path(sys.argv[1]))
