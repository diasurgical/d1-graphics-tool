"""Turns the menu and the load screens in ../pictures into the files of the game.

usage: python pictures.py <D1GraphicsTool> <mod folder>

The pictures already have their final colors, so nothing is lost. Each becomes a palette, all of it for wide screens, and the
middle of it for the others.
"""
import subprocess
import sys
import tempfile
from pathlib import Path

from PIL import Image

TOOL, MOD = sys.argv[1], Path(sys.argv[2])
PICTURES = Path(__file__).resolve().parents[1] / 'pictures'

with tempfile.TemporaryDirectory() as tmp:
    for name in ('gendata/cutl1d', 'gendata/cutstart', 'gendata/cuttt', 'levels/workshop/workshopload', 'ui_art/mainmenu'):
        path = MOD / name
        path.parent.mkdir(parents=True, exist_ok=True)
        picture = Image.open(PICTURES / f'{path.name}.png')
        assert picture.mode == 'P' and picture.size == (1366, 480), f'{name}: has to be 1366x480 with a palette'
        colors = bytes(picture.getpalette()).ljust(768, b'\0')
        middle = picture.crop((363, 0, 1003, 480))
        menu = name.startswith('ui_art/')   # a PCX, which has the palette in it
        palette = Path(tmp) / 'menu.pal' if menu else Path(f'{path}.pal')
        palette.write_bytes(colors)
        parts = [(picture, f'{path}w.clx')]
        if menu:
            middle.save(f'{path}.pcx')
        else:
            parts.append((middle, f'{path}.cel'))
        for part, output in parts:
            part.save(f'{tmp}/part.pcx')
            subprocess.run([TOOL, 'convert', '-p', str(palette), f'{tmp}/part.pcx', output], check=True, stdout=subprocess.DEVNULL)
