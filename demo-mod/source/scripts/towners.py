"""Makes the sprites of the towners: the mannequin, cut to the size of a towner and in the colors of the dummies.

usage: python towners.py <D1GraphicsTool> <mod folder>

The frames are played in the order of animOrder in towners.tsv, see tables.py.
"""
import subprocess
import sys
import tempfile
from pathlib import Path

from PIL import Image

TOOL, MOD = sys.argv[1], Path(sys.argv[2])
PAL = Path(__file__).resolve().parents[1] / 'default.pal'
DUMMIES = MOD / 'monsters/mannequin'
# name, TRN file of a dummy, direction (0 is south, then clockwise)
TOWNERS = [('smith', 'iron', 1), ('healer', 'porcelain', 7), ('tavern', 'painted', 1), ('story', 'charred', 0), ('drunk', None, 0),
           ('witch', 'ebony', 0), ('barmaid', 'lacquered', 0), ('boy', 'crash', 0), ('farmer', 'practice', 0)]

raw = PAL.read_bytes()
colors = [tuple(raw[i * 3:i * 3 + 3]) for i in range(256)]
index = {colors[i]: i for i in range(254, 127, -1)}


def convert(*args):
    subprocess.run([TOOL, 'convert', *map(str, args)], check=True, stdout=subprocess.DEVNULL)


with tempfile.TemporaryDirectory() as tmp:
    tmp = Path(tmp)
    sheets = {}
    for action in 'na':
        convert('-p', PAL, DUMMIES / f'mannequin{action}.cl2', tmp / f'{action}.png')
        sheets[action] = Image.open(tmp / f'{action}.png').convert('RGBA')
    for name, trn, direction in TOWNERS:
        change = (DUMMIES / f'{trn}.trn').read_bytes() if trn else bytes(range(256))
        folder = tmp / name
        folder.mkdir()
        count = 0
        # standing, and for the smith also the swing of his club
        for sheet in [sheets['n']] + ([sheets['a']] if name == 'smith' else []):
            for x in range(0, sheet.width, 128):
                frame = sheet.crop((x + 16, direction * 128 + 32, x + 112, direction * 128 + 128))
                for px in range(96):
                    for py in range(96):
                        *color, alpha = frame.getpixel((px, py))
                        color = tuple(color)
                        if alpha and color in index:
                            frame.putpixel((px, py), (*colors[change[index[color]]], 255))
                frame.save(folder / f'{count:02}.png')
                count += 1
        out = MOD / 'towners/dummies' / f'{name}.cel'
        out.parent.mkdir(parents=True, exist_ok=True)
        convert(folder, out)
