"""Draws the maps of the mod from a plan of their rooms: as TMX for Tiled, and as DUN for the game.

usage: python maps.py <D1GraphicsTool> <tiled folder of the repository> <mod folder>

The TMX files go to ../maps. To change one by hand, see the README there. Running this again overwrites them.
"""
import graphlib
import re
import struct
import subprocess
import sys
from pathlib import Path

TOOL, KIT, MOD = sys.argv[1], Path(sys.argv[2]), Path(sys.argv[3])
MAPS = Path(__file__).resolve().parents[1] / 'maps'
FLOOR, PILLAR, ROCK, WAY_BACK = 13, 15, 22, 207
ARCH, DOOR, GRATE, OPEN = 'arch', 'door', 'grate', 'open'
V = {ARCH: 11, DOOR: 25, GRATE: 35, OPEN: 0}   # megatiles for a wall on the left side of a tile
H = {ARCH: 12, DOOR: 26, GRATE: 36, OPEN: 0}   # and on the right side
STAIRS_UP = ((0, 66, 6), (63, 64, 65), (0, 67, 68))
STAIRS_DOWN = ((62, 57, 58), (61, 59, 60))

# tile ids of the tilesets of the kit
MONSTERS = {'zombie': 0, 'carver': 5, 'skeleton': 8, 'corpse': 9, 'bow': 20, 'captain': 24, 'scavenger': 16}
OBJECTS = {'small chest': 0, 'chest': 2, 'large chest': 4, 'barrel': 6, 'explosive barrel': 7, 'candle': 32}

script = (KIT / 'extensions/diablo-dun.js').read_text()


def ids(name):
    """The numbers the DUN format has for the tiles of a tileset of the kit"""
    body = re.sub(r'//.*|/\*.*?\*/', '', re.search(name + r' = \[(.*?)\];', script, re.S).group(1), flags=0)
    return [None if v in ('null', 'undefined') else int(v) for v in re.findall(r'-?\d+|null|undefined', body)]


TIL = list(struct.iter_unpack('<4H', (MOD / 'levels/l1data/l1.til').read_bytes()))
SOL = (MOD / 'levels/l1data/l1.sol').read_bytes()
MONSTER_IDS, OBJECT_IDS = ids('monsterIdToTileId'), ids('objectIdToTileId')


class Map:
    def __init__(self, name, path, width, height, rooms, walls, shapes=()):
        """rooms are (left, top, right, bottom) in tiles. Each has its upper walls on its first row and column, and its lower ones on
        the row and column after the last. walls is what is in a wall other than stone, (side, x, y): kind"""
        self.name, self.path, self.width, self.height, self.rooms, self.walls = name, path, width, height, rooms, walls
        self.grid = [[self.tile(x, y) for x in range(width)] for y in range(height)]
        for x, y, rows in shapes:
            for dy, row in enumerate(rows):
                for dx, n in enumerate(row):
                    if n:
                        self.grid[y + dy][x + dx] = n
        self.monsters, self.objects = [], []

    def room(self, x, y):
        return next((n + 1 for n, (a, b, c, d) in enumerate(self.rooms) if a <= x < c and b <= y < d), 0)

    def v(self, x, y):
        return 0 if self.room(x - 1, y) == self.room(x, y) else V.get(self.walls.get(('v', x, y)), 1)

    def h(self, x, y):
        return 0 if self.room(x, y - 1) == self.room(x, y) else H.get(self.walls.get(('h', x, y)), 2)

    def tile(self, x, y):
        a, b, up, left = self.v(x, y), self.h(x, y), self.v(x, y - 1), self.h(x - 1, y)
        if not self.room(x, y):
            if a and b:
                return 21
            if a:
                return 18 if up else 23
            if b:
                return 19 if left else 24
            return 20 if up and left else ROCK
        if a and b:
            return {(11, 12): 5, (1, 12): 10, (11, 2): 14}.get((a, b), 4)
        if a:
            return a if up else {1: 6, 11: 8}[a]
        if b:
            return b if left else {2: 7, 12: 9}[b]
        if up and left:
            return 3
        return 16 if up else 17 if left else FLOOR

    def shapes(self):
        """The rooms for the walls that fade: number, left, top, right, bottom in subtiles. A lower wall with rock below it belongs to
        the room with its whole tile, as in the random levels of the game. Of two shapes the last one counts, so a room comes after
        those it begins at"""
        after = {n: [m for m, (a, b, c, d) in enumerate(self.rooms) if m != n and (c == x and b <= y2 and y <= d or d == y and a <= x2 and x <= c)]
                 for n, (x, y, x2, y2) in enumerate(self.rooms)}
        for n in graphlib.TopologicalSorter(after).static_order():
            a, b, c, d = self.rooms[n]
            yield n + 1, a * 2 + 1, b * 2 + 1, c * 2 + 2, d * 2 + 2

    def put(self, what, *places):
        """Places are in subtiles, two for each tile"""
        kind, tiles = (self.monsters, MONSTERS) if what in MONSTERS else (self.objects, OBJECTS)
        for place in places:
            subtile = TIL[self.grid[place[1] // 2][place[0] // 2] - 1][place[0] % 2 + place[1] % 2 * 2]
            assert not SOL[subtile] & 1, f'{self.name}: {what} at {place} is in a wall'
            kind.append((tiles[what], *place))

    def tmx(self):
        size = {'Monsters': 160, 'Objects': 128}
        out = [f'<?xml version="1.0" encoding="UTF-8"?>\n<map version="1.10" orientation="isometric" renderorder="right-down" width="{self.width}" '
               f'height="{self.height}" tilewidth="128" tileheight="64" infinite="0" nextlayerid="5" '
               f'nextobjectid="{1 + len(self.monsters) + len(self.objects) + len(self.rooms)}">\n'
               ' <tileset firstgid="1" source="tilesets/monsters.tsx"/>\n <tileset firstgid="109" source="tilesets/objects.tsx"/>\n'
               ' <tileset firstgid="200" source="tilesets/crashtest.tsx"/>\n'
               f' <layer id="1" name="Tile Layer 1" width="{self.width}" height="{self.height}">\n  <data encoding="csv">\n']
        out.append(',\n'.join(','.join(str(199 + n) for n in row) for row in self.grid) + '\n</data>\n </layer>\n')
        number = 1
        for layer, name, first, things in ((2, 'Monsters', 1, self.monsters), (3, 'Objects', 109, self.objects)):
            out.append(f' <objectgroup id="{layer}" name="{name}">\n')
            for tile, x, y in things:
                out.append(f'  <object id="{number}" gid="{first + tile}" x="{(x + 1) * 32}" y="{(y + 1) * 32}" width="{size[name]}" height="{size[name]}"/>\n')
                number += 1
            out.append(' </objectgroup>\n')
        out.append(' <objectgroup color="#ff3040" id="4" name="Transparency">\n')
        for n, a, b, c, d in self.shapes():
            out.append(f'  <object id="{number}" name="{n}" x="{a * 32}" y="{b * 32}" width="{(c - a) * 32}" height="{(d - b) * 32}"/>\n')
            number += 1
        return ''.join(out) + ' </objectgroup>\n</map>\n'

    def dun(self):
        w, h = self.width * 2, self.height * 2
        layers = [[0] * (w * h) for _ in range(4)]   # unused, monsters, objects, rooms
        for tile, x, y in self.monsters:
            layers[1][y * w + x] = MONSTER_IDS.index(tile) + 1
        for tile, x, y in self.objects:
            layers[2][y * w + x] = OBJECT_IDS.index(tile)
        for n, a, b, c, d in self.shapes():
            for y in range(b, d):
                for x in range(a, c):
                    layers[3][y * w + x] = n
        values = [self.width, self.height, *sum(self.grid, []), *sum(layers, [])]
        return struct.pack(f'<{len(values)}H', *values)

    def save(self):
        (MAPS / (self.name + '.tmx')).write_text(self.tmx())
        path = MOD / self.path
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(self.dun())


def pillars(*places):
    return [(x, y, ((PILLAR,),)) for x, y in places]


# ---------- the Poisoned Water Supply. The game puts the hero at 31, 83 and the way back at 30, 83, so there is an arch beside it.
# The map has to fill the level, which has 40 by 40 tiles: the game would fill the rest with tiles that are walls here
water = Map('water', 'levels/l3data/foulwatr.dun', 40, 40, [
    (6, 27, 14, 37),    # 1 where the hero arrives
    (14, 30, 20, 34),   # 2 a passage
    (20, 24, 34, 37),   # 3 the hall
    (25, 14, 29, 24),   # 4 the way up
    (19, 3, 35, 14),    # 5 the crash hall
    (6, 5, 19, 17),     # 6 the spring
    (9, 17, 12, 27),    # 7 the way back down, behind a grate
    (2, 32, 6, 35),     # 8 the way out
], {('v', 14, 31): ARCH, ('v', 14, 32): ARCH, ('v', 20, 31): ARCH, ('v', 20, 32): ARCH, ('h', 26, 24): ARCH, ('h', 27, 24): ARCH,
    ('h', 26, 14): ARCH, ('h', 27, 14): ARCH, ('v', 19, 8): GRATE, ('v', 19, 9): ARCH, ('v', 19, 10): GRATE, ('h', 10, 17): ARCH,
    ('h', 10, 27): GRATE, ('v', 6, 33): ARCH},
    [(7, 33, ((WAY_BACK,),)), (5, 33, ((WAY_BACK,),)), *pillars((24, 28), (29, 28), (24, 33), (29, 33), (23, 7), (27, 7), (31, 7), (10, 9), (14, 9), (10, 13), (14, 13))])
water.put('skeleton', (36, 63), (44, 55), (46, 70), (62, 52), (62, 70), (54, 40), (54, 32))
water.put('zombie', (22, 58), (24, 70), (56, 62), (64, 60), (48, 62), (20, 46))
water.put('captain', (50, 10), (58, 10), (44, 22), (64, 22), (66, 12), (52, 20))
water.put('corpse', (18, 16), (26, 16), (18, 28), (30, 22), (24, 22), (32, 14))
water.put('candle', (15, 63), (15, 70), (44, 51), (62, 51), (42, 9), (64, 9), (15, 13), (34, 13))
# no plain barrels: some hide a monster, and the water isn't clean before the hero has found them all
water.put('explosive barrel', (52, 60), (52, 15), (44, 15), (60, 15), (15, 57), (66, 72), (65, 72), (40, 8))
water.put('small chest', (22, 40), (66, 71))
water.put('chest', (66, 51), (40, 25))
water.put('large chest', (15, 11))

# ---------- the workshop, a town. No arches: in a town the game draws no tops over them
workshop = Map('workshop', 'levels/workshop/workshop.dun', 40, 40, [
    (14, 14, 25, 25),   # 1 the hall
    (25, 17, 32, 23),   # 2 the way down
    (16, 8, 23, 14),    # 3 the storeroom
    (8, 16, 14, 23),    # 4 the paint shop
], {('v', 25, 19): OPEN, ('v', 25, 20): OPEN, ('h', 19, 14): OPEN, ('h', 20, 14): OPEN, ('v', 14, 19): OPEN, ('v', 14, 20): OPEN},
    [(28, 19, STAIRS_DOWN), *pillars((16, 16), (22, 16), (16, 22), (22, 22))])

for m in (water, workshop):
    m.save()

# the tileset of the mod for Tiled
sheet = MAPS / 'tilesets/crashtest.png'
sheet.parent.mkdir(parents=True, exist_ok=True)
subprocess.run([TOOL, 'convert', '--isometric', '--columns', '16', '--specials', MOD / 'levels/l1data/l1s.cel', '-p', MOD / 'levels/l1data/l1_1.pal',
                MOD / 'levels/l1data/l1.cel', sheet], check=True, stdout=subprocess.DEVNULL)
tsx = (KIT / 'tilesets/cathedral_mega.tsx').read_text()
tsx = re.sub('name="cathedral"', 'name="crashtest"', tsx, count=1)
tsx = re.sub('source="l1_til.png"', 'source="crashtest.png"', tsx)
(sheet.parent / 'crashtest.tsx').write_text(tsx)
