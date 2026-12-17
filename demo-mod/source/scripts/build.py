"""Makes the finished mod: a copy of ../../crashtest with the pictures, the music and the intro added, and the MPQ of it.

usage: python build.py <D1GraphicsTool> <output folder>

Needs Python 3.9 or later with Pillow and numpy, and ffmpeg. The output is the folder crashtest and crashtest.mpq.
"""
import os
import shutil
import subprocess
import sys
from pathlib import Path

TOOL, OUT = (str(Path(p).resolve()) for p in sys.argv[1:3])
SCRIPTS = Path(__file__).resolve().parent
MOD = Path(OUT) / 'crashtest'
assert MOD != SCRIPTS.parents[1] / 'crashtest', 'the output needs a folder of its own'
os.environ.setdefault('QT_QPA_PLATFORM', 'offscreen')

shutil.copytree(SCRIPTS.parents[1] / 'crashtest', MOD, dirs_exist_ok=True)
subprocess.run([sys.executable, SCRIPTS / 'pictures.py', TOOL, MOD], check=True)
subprocess.run([sys.executable, SCRIPTS / 'music.py', MOD], check=True)
subprocess.run([TOOL, 'video', '--quality', '50', SCRIPTS.parent / 'intro.mp4', MOD / 'gendata/diablo1.smk'], check=True)
subprocess.run([TOOL, 'pack', MOD, MOD.with_suffix('.mpq')], check=True)
