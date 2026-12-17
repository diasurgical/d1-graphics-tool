"""Makes inspector.trn: the rogue in black, with the yellow of a crash test.

usage: python inspector.py <mod folder>
"""
import sys
from pathlib import Path

table = list(range(256))
for i in range(16):   # 208-223 is her leather, 240-254 goes from white to black
    table[208 + i] = min(244 + i * 2 // 3, 254)
for i in range(8):    # 152-159 are its highlights, 144-151 the yellow
    table[152 + i] = 144 + i
(Path(sys.argv[1]) / 'plrgfx/inspector.trn').write_bytes(bytes(table))
