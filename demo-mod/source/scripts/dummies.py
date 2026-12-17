"""Makes the dummies and their unique versions, and turns off the monsters and equipment of the game.

usage: python dummies.py <DevilutionX source> <D1GraphicsTool> <mod folder>

It needs the mannequin in monsters/mannequin of the mod.
"""
import csv
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from PIL import Image

SRC, TOOL, OUT = sys.argv[1:4]
SOURCE = Path(__file__).resolve().parents[1]
DEFAULT_PAL = SOURCE / 'default.pal'
TMP = tempfile.mkdtemp()
raw = DEFAULT_PAL.read_bytes()
PAL = [tuple(raw[3 * i:3 * i + 3]) for i in range(256)]
INV = {PAL[i]: i for i in range(254, 127, -1)}

# ---------- colors: ramps from light to dark, (ramp, first, last) picks a part of one
RAMP = {'beige': range(192, 208), 'tan': range(208, 224), 'pink': range(224, 240), 'gray': range(240, 255), 'rust': range(160, 176), 'steel': range(176, 192),
        'blue': range(128, 136), 'red': range(136, 144), 'yellow': range(144, 152), 'orange': range(152, 160),
        'gold': [144, 145, 192, 193, 193, 194, 194, 195, 195, 196, 198, 200, 216, 218, 219, 221]}
def ramp(spec):
    name, a, b = spec if isinstance(spec, tuple) else (spec, 0, 1)
    r = list(RAMP[name]); n = len(r) - 1; return [r[round((a + (b - a) * i / 15) * n)] for i in range(16)]
def trn(body, joints, club):
    """The mannequin: wood 192-207, joints 160-175 and 224-239, the club and the shoulders 208-223"""
    t = list(range(256)); b, j, c = ramp(body), ramp(joints), ramp(club)
    for i in range(16): t[192+i] = b[i]; t[160+i] = t[224+i] = j[i]; t[208+i] = c[i]
    return t
USED = None
def over(first, final):
    """The unique TRN is applied on the colors of the type, so it maps those to the final ones"""
    u = list(range(256)); votes = {}
    for i in range(160, 240): votes.setdefault(first[i], {}).setdefault(final[i], 0); votes[first[i]][final[i]] += USED.get(i, 0) + .01
    for k, v in votes.items(): u[k] = max(v, key=v.get)
    return u
def write(path, data):
    path = f'{OUT}/{path}'; os.makedirs(os.path.dirname(path), exist_ok=True); open(path, 'wb').write(data if isinstance(data, bytes) else data.encode())
def rows(path):
    return list(csv.reader(open(path, newline='', encoding='utf-8'), delimiter='\t', quoting=csv.QUOTE_NONE))
def tsv(rs): return ''.join('\t'.join(map(str, r)) + '\n' for r in rs)
def tool(*a): subprocess.run([TOOL, 'convert', *map(str, a)], check=True, stdout=subprocess.DEVNULL, env={**os.environ, 'QT_QPA_PLATFORM': 'offscreen'})

G = 'monsters/mannequin/mannequin'
write(G + 's.cl2', open(f'{OUT}/{G}a.cl2', 'rb').read())   # the special attack is the normal one
tool('-p', DEFAULT_PAL, f'{OUT}/{G}n.cl2', TMP + '/n.png')
SHEET = Image.open(TMP + '/n.png').convert('RGBA'); USED = {}
for y in range(SHEET.height):
    for x in range(SHEET.width):
        p = SHEET.getpixel((x, y))
        if p[3] and p[:3] in INV: USED[INV[p[:3]]] = USED.get(INV[p[:3]], 0) + 1

# The game loads at most 8 types of one sprite on a level, and monsters with the same sprite need the same animations.
# So the stand-ins for the game's monsters have copies of it.
COPIES = 2
for n in range(1, COPIES + 1):
    for a in 'nwahds': write(f'monsters/mannequin/standin{n}{a}.cl2', open(f'{OUT}/{G}{a}.cl2', 'rb').read())

# the names of the dummies in other languages, as each needs a table of its own
NAMES = {
    'Practice Dummy': ('Øvedukke', 'Übungspuppe'), 'Mannequin': ('Mannequin', 'Gliederpuppe'), 'Crash Dummy': ('Crashdukke', 'Crashtest-Dummy'),
    'Charred Dummy': ('Forkullet dukke', 'Verkohlte Puppe'), 'Porcelain Dummy': ('Porcelænsdukke', 'Porzellanpuppe'),
    'Painted Dummy': ('Malet dukke', 'Bemalte Puppe'), 'Iron Dummy': ('Jerndukke', 'Eisenpuppe'), 'Hollow Dummy': ('Hul dukke', 'Hohle Puppe'),
    'Ember Dummy': ('Glødedukke', 'Glutpuppe'), 'Lacquered Dummy': ('Lakeret dukke', 'Lackierte Puppe'), 'Gilded Dummy': ('Forgyldt dukke', 'Vergoldete Puppe'),
    'Ebony Dummy': ('Ibenholtsdukke', 'Ebenholzpuppe'),
    'Old Sawdust': ('Gamle Savsmuld', 'Altes Sägemehl'), 'Lord of Splinters': ('Splinternes herre', 'Herr der Splitter'), 'Head-On Harry': ('Frontal-Harry', 'Frontal-Harry'),
    'Cinderjack': ('Askejakob', 'Schlackenhans'), 'Lady Crackle': ('Lady Krakelé', 'Lady Krakelee'), 'The Second Coat': ('Andet lag', 'Der zweite Anstrich'),
    'Ironside the Unbent': ('Jernside den Ubøjelige', 'Eisenseite der Unbeugsame'), 'Nobody Within': ('Ingen hjemme', 'Niemand Darin'),
    'Smoulderheart': ('Ulmehjerte', 'Schwelherz'), 'The Varnished King': ('Den ferniserede konge', 'Der gefirnisste König'),
    'Goldleaf the Vain': ('Bladguld den Forfængelige', 'Blattgold der Eitle'), 'Grandfather Ebony': ('Bedstefar Ibenholt', 'Großvater Ebenholz'),
}
def translate(path, head, rows):
    for n, language in enumerate(('da', 'de')):
        write(f'{path}_{language}.tsv', tsv([head] + [[NAMES[v][n] if c == 'name' else v for c, v in zip(head, r)] for r in rows]))

# ---------- the dummies, from the first levels to the last
# Magma, Storm, Acid and BoneDemon crash: the game only loads those missiles for its own monsters
# id, name, trn, levels, level, hit points, ai, intelligence, flags, to hit, damage, armor, resistance, in hell, experience, body, joints, club
F, L, M = 'FIRE', 'LIGHTNING', 'MAGIC'
DUMMIES = [
    ('PRACTICE', 'Practice Dummy', 'practice', 1, 2, 1, 3, 6, 'Zombie', 0, '', 10, 1, 4, 5, '', 'IMMUNE_MAGIC', 54, ('rust', 0, .8), ('beige', .4, 1), ('gray', .3, .9)),
    ('MANNEQUIN', 'Mannequin', '', 1, 3, 2, 6, 10, 'SkeletonMelee', 1, '', 25, 2, 6, 10, 'RESIST_MAGIC', 'IMMUNE_MAGIC,RESIST_LIGHTNING', 70, None, None, None),
    ('CRASH', 'Crash Dummy', 'crash', 2, 5, 4, 14, 24, 'Rhino', 1, '', 30, 4, 9, 15, 'RESIST_LIGHTNING', 'IMMUNE_LIGHTNING,RESIST_FIRE', 160, 'yellow', ('gray', .7, 1), ('gray', .5, 1)),
    ('CHARRED', 'Charred Dummy', 'charred', 3, 6, 6, 18, 34, 'SkeletonMelee', 3, '', 40, 5, 11, 20, 'IMMUNE_FIRE', 'IMMUNE_FIRE,RESIST_MAGIC', 280, ('gray', .6, 1), ('rust', 0, .9), ('gray', .4, .95)),
    ('PORCELAIN', 'Porcelain Dummy', 'porcelain', 4, 7, 8, 16, 28, 'Bat', 2, '', 60, 6, 12, 25, 'RESIST_MAGIC', 'IMMUNE_MAGIC,RESIST_FIRE', 420, ('gray', 0, .6), 'blue', ('steel', 0, .8)),
    ('PAINTED', 'Painted Dummy', 'painted', 5, 8, 10, 35, 55, 'GoatMelee', 1, 'SEARCH', 55, 8, 16, 35, 'RESIST_LIGHTNING', 'IMMUNE_LIGHTNING,RESIST_MAGIC', 620, 'steel', ('yellow', .1, 1), 'tan'),
    ('IRON', 'Iron Dummy', 'iron', 6, 10, 13, 70, 100, 'Fat', 1, '', 60, 10, 20, 60, 'RESIST_FIRE,RESIST_MAGIC', 'IMMUNE_FIRE,RESIST_MAGIC', 1100, ('gray', .2, 1), ('gray', .5, 1), ('steel', .1, 1)),
    ('HOLLOW', 'Hollow Dummy', 'hollow', 8, 12, 16, 60, 90, 'Sneak', 2, 'HIDDEN', 75, 10, 20, 45, 'RESIST_MAGIC', 'IMMUNE_MAGIC,RESIST_LIGHTNING', 1500, ('steel', .4, 1), 'blue', ('steel', .2, 1)),
    ('EMBER', 'Ember Dummy', 'ember', 9, 13, 19, 70, 110, 'Succubus', 1, 'CAN_OPEN_DOOR,SEARCH', 75, 8, 20, 50, 'IMMUNE_FIRE', 'IMMUNE_FIRE,RESIST_LIGHTNING', 2100, ('gray', .55, .95), ('orange', 0, .7), ('orange', .1, .9)),
    ('LACQUERED', 'Lacquered Dummy', 'lacquered', 10, 14, 22, 100, 150, 'Butcher', 2, 'CAN_OPEN_DOOR,SEARCH', 90, 14, 26, 60, 'RESIST_LIGHTNING', 'IMMUNE_LIGHTNING,RESIST_FIRE', 2700, 'pink', ('gray', .6, 1), ('gray', .5, 1)),
    ('GILDED', 'Gilded Dummy', 'gilded', 12, 15, 26, 130, 190, 'SkeletonMelee', 3, 'CAN_OPEN_DOOR,SEARCH', 110, 18, 30, 75, 'RESIST_MAGIC,RESIST_LIGHTNING', 'IMMUNE_LIGHTNING,RESIST_MAGIC', 3900, 'gold', ('red', .1, 1), ('gray', 0, .7)),
    ('EBONY', 'Ebony Dummy', 'ebony', 13, 15, 28, 90, 130, 'Counselor', 3, 'CAN_OPEN_DOOR', 110, 18, 32, 60, 'RESIST_FIRE,RESIST_MAGIC', 'IMMUNE_FIRE,IMMUNE_MAGIC', 4600, ('gray', .7, 1), ('beige', 0, .7), ('beige', .1, .9)),
]
# type, name, trn, level, hit points, ai (None: of the type), intelligence, damage, resistance, pack, body, joints, club
UNIQUES = [
    ('PRACTICE', 'Old Sawdust', 'sawdust', 1, 26, None, 2, 2, 6, '', 'Leashed', ('beige', 0, .6), ('rust', .2, 1), ('tan', .3, 1)),
    ('MANNEQUIN', 'Lord of Splinters', 'splinters', 2, 60, None, 3, 4, 10, 'RESIST_LIGHTNING', 'Leashed', None, None, None),
    ('CRASH', 'Head-On Harry', 'headon', 3, 90, None, 3, 6, 13, 'IMMUNE_LIGHTNING', 'Independent', ('orange', 0, .85), ('gray', 0, .5), ('gray', 0, .6)),
    ('CHARRED', 'Cinderjack', 'cinderjack', 4, 110, None, 3, 7, 15, 'IMMUNE_FIRE,RESIST_MAGIC', 'Leashed', ('gray', .75, 1), ('orange', 0, .6), ('red', .2, .9)),
    ('PORCELAIN', 'Lady Crackle', 'crackle', 6, 150, None, 3, 9, 18, 'RESIST_MAGIC,RESIST_FIRE', 'Independent', ('steel', 0, .6), ('red', .1, .9), ('red', .2, 1)),
    ('PAINTED', 'The Second Coat', 'secondcoat', 7, 200, 'SkeletonMelee', 3, 10, 20, 'RESIST_LIGHTNING,RESIST_FIRE', 'Leashed', ('blue', .05, .95), ('gray', 0, .6), ('gold', 0, 1)),
    ('IRON', 'Ironside the Unbent', 'ironside', 9, 340, None, 3, 14, 28, 'RESIST_FIRE,RESIST_MAGIC,RESIST_LIGHTNING', 'Leashed', ('rust', 0, .85), ('gray', .3, 1), ('gray', .1, .9)),
    ('HOLLOW', 'Nobody Within', 'nobody', 10, 280, None, 3, 14, 28, 'IMMUNE_MAGIC,RESIST_LIGHTNING', 'Independent', ('gray', .82, 1), ('gray', 0, .4), ('gray', .5, 1)),
    ('EMBER', 'Smoulderheart', 'smoulderheart', 11, 380, None, 3, 16, 30, 'IMMUNE_FIRE,RESIST_MAGIC', 'Leashed', ('orange', .25, 1), ('yellow', 0, .6), ('yellow', .1, .9)),
    ('LACQUERED', 'The Varnished King', 'varnished', 12, 480, None, 3, 20, 36, 'RESIST_FIRE,RESIST_LIGHTNING', 'Leashed', ('red', .15, 1), ('gold', 0, 1), ('gold', 0, 1)),
    ('GILDED', 'Goldleaf the Vain', 'goldleaf', 14, 560, None, 3, 24, 42, 'RESIST_MAGIC,RESIST_LIGHTNING,RESIST_FIRE', 'Independent', ('gray', 0, .5), ('yellow', 0, .8), ('yellow', .1, .9)),
    ('EBONY', 'Grandfather Ebony', 'grandfather', 15, 520, None, 3, 26, 46, 'IMMUNE_FIRE,RESIST_MAGIC', 'Leashed', ('gray', .78, 1), ('red', 0, .7), ('red', .1, .9)),
]
head, *game = rows(SRC + '/assets/txtdata/monsters/monstdat.tsv'); C = {n: i for i, n in enumerate(head)}
LOOK = {'assetsSuffix': 'mannequin\\mannequin', 'soundSuffix': '', 'width': 128, 'image': 600, 'hasSpecial': 'true', 'hasSpecialSound': 'false',
        'frames[6]': '12,8,14,7,16,14', 'rate[6]': '3,1,1,1,1,1', 'animFrameNum': 8, 'animFrameNumSpecial': 8, 'selectionRegion': 'Bottom,Middle'}
def row(base, **v):
    r = list(base)
    for k, x in v.items(): r[C[k]] = x
    return r
skeleton = next(r for r in game if r[0] == 'MT_WSKELAX'); mine = []; TRN = {}
for id_, name, t, lo, hi, lvl, hp0, hp1, ai, iq, flags, hit, d0, d1, ac, res, hell, xp, *look in DUMMIES:
    TRN[id_] = trn(*look) if t else list(range(256))
    if t: write(f'monsters/mannequin/{t}.trn', bytes(TRN[id_]))
    mine.append(row(skeleton, **{**LOOK, '_monster_id': 'MT_' + (id_ if id_ == 'MANNEQUIN' else 'DUMMY_' + id_), 'name': name, 'trnFile': f'mannequin\\{t}' if t else '', 'availability': 'Always',
        'minDunLvl': lo, 'maxDunLvl': hi, 'level': lvl, 'hitPointsMinimum': hp0, 'hitPointsMaximum': hp1, 'ai': ai, 'abilityFlags': flags, 'intelligence': iq, 'toHit': hit, 'minDamage': d0, 'maxDamage': d1,
        'toHitSpecial': hit, 'minDamageSpecial': d0, 'maxDamageSpecial': d1, 'armorClass': ac, 'monsterClass': 'Undead', 'resistance': res, 'resistanceHell': hell, 'treasure': '', 'exp': xp}))
write('txtdata/monsters/dummies.tsv', tsv([head] + mine))
translate('txtdata/monsters/dummies', head, mine)

uhead, *_ = rows(SRC + '/assets/txtdata/monsters/unique_monstdat.tsv'); us = []
for (id_, name, t, lvl, hp, ai, iq, d0, d1, res, pack, *look) in UNIQUES:
    of = next(d for d in DUMMIES if d[0] == id_)
    if look[0]:
        u = over(TRN[id_], trn(*look)); write(f'monsters/monsters/{t}.trn', bytes(u))
    else:
        u = list(open(f'{OUT}/monsters/monsters/{t}.trn', 'rb').read())  # made by hand for the guide
    v = dict(type='MT_' + (id_ if id_ == 'MANNEQUIN' else 'DUMMY_' + id_), name=name, trn=t, level=lvl, maxHp=hp, ai=ai or of[8], intelligence=iq, minDamage=d0, maxDamage=d1, resistance=res, monsterPack=pack, talkMessage='')
    us.append([v.get(n, 0) for n in uhead])
write('txtdata/monsters/unique_dummies.tsv', tsv([uhead] + us))
translate('txtdata/monsters/unique_dummies', uhead, us)

# ---------- the monsters of the game: never picked, and dummies when a quest, a map or the last level calls them
def stand_in(n, r):
    lvl = int(r[C['level']]); fit = [d for d in DUMMIES if d[2]]; d = min(fit, key=lambda d: abs(d[5] - lvl))
    v = {**LOOK, 'assetsSuffix': f'mannequin\\standin{n % COPIES + 1}', 'soundSuffix': LOOK['assetsSuffix'], 'trnFile': 'mannequin\\' + d[2], 'availability': 'Never'}
    if r[0] not in ('MT_GOLEM', 'MT_DIABLO'): v['name'] = d[1]
    return row(r, **v)
write('txtdata/monsters/monstdat.tsv', tsv([head] + [stand_in(n, r) for n, r in enumerate(game)]))

# ---------- the items of the game: what is left on
ihead, *its = rows(SRC + '/assets/txtdata/items/itemdat.tsv'); I = {n: i for i, n in enumerate(ihead)}
WEAPONS = ('Sword', 'Axe', 'Bow', 'Mace', 'Staff')
# the slain hero on level 9 is searched for an item with exactly this icon, the game hangs if it can't drop
SLAIN = ('BREAST_PLATE', 'LONG_BATTLE_BOW', 'WAR_STAFF', 'BASTARD_SWORD', 'BATTLE_AXE')
first = {}
for r in its:
    k = r[I['itemType']]
    if r[I['dropRate']] != '0' and k not in ('Misc', 'Gold') + WEAPONS and (k not in first or int(r[I['minMonsterLevel']]) < int(first[k][I['minMonsterLevel']])): first[k] = r
off = 0
for r in its:
    k = r[I['itemType']]
    if r[I['dropRate']] == '0' or k in ('Misc', 'Gold') or first.get(k) is r or r[I['cursorGraphic']] in SLAIN: continue
    r[I['dropRate']] = '0'; off += 1
write('txtdata/items/itemdat.tsv', tsv([ihead] + its))
print('items off:', off, '| still on:', ', '.join(r[I['name']] for r in its if r[I['dropRate']] != '0' and r[I['itemType']] not in ('Misc', 'Gold')))

shutil.rmtree(TMP)
