"""Makes the tables of the game that the mod changes: quests, objects, classes, towners, spells, and the powers of magic items. Also
keeps the unique items of the game from dropping. Run it after dummies.py, which makes the table of the items.

usage: python tables.py <DevilutionX source> <mod folder>
"""
import sys
from pathlib import Path

TABLES, MOD = Path(sys.argv[1]) / 'assets/txtdata', Path(sys.argv[2]) / 'txtdata'


class Table:
    def __init__(self, path, name=None):
        self.name = name or path.relative_to(TABLES if TABLES in path.parents else MOD)
        self.columns, *self.rows = [line.split('\t') for line in path.read_text(encoding='utf-8').splitlines()]

    def find(self, column, value):
        rows = [row for row in self.rows if row[self.columns.index(column)] == value]
        assert rows, f'{self.name}: no {value}'
        return rows[0]

    def set(self, row, **values):
        for column, value in values.items():
            row[self.columns.index(column)] = str(value)

    def add(self, **values):
        self.rows.append([str(values.get(column, '')) for column in self.columns])

    def save(self):
        path = MOD / self.name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(''.join('\t'.join(row) + '\n' for row in [self.columns, *self.rows]), encoding='utf-8')


# ---------- quests
quests = Table(TABLES / 'quests/questdat.tsv')
quests.set(quests.find('qlstr', 'The Magic Rock'), qlstr='The Fallen Star', qdlvl=7)
objects = Table(TABLES / 'objects/objdat.tsv')
objects.set(objects.find('id', 'OBJ_STAND'), minLevel=7, maxLevel=7)   # what the star lies on
objects.save()
# The map of this quest is in the caves. As a level of the cathedral, it can be a map with the tileset of the mod
quests.set(quests.find('qlstr', 'Poisoned Water Supply'), qlvlt='DTYPE_CATHEDRAL')
# These start in the dungeon, so on a level that doesn't exist they are off. The towners start the others, and would still ask
for name in ('The Butcher', 'Gharbad The Weak', 'Zhar the Mad', 'Valor', 'Halls of the Blind', 'The Chamber of Bone', 'Black Mushroom',
             'Warlord of Blood', 'Lachdanan'):
    row = quests.find('qlstr', name)
    quests.set(row, qdlvl=25)
    if row[quests.columns.index('qdmultlvl')] != '-1':
        quests.set(row, qdmultlvl=25)
quests.save()

# ---------- classes: only the ones of the mod. The rows have to stay, so the others need Hellfire. With less than two classes
# in the menu, the game crashes after entering the name of a new hero
for name in ('warrior', 'rogue', 'sorcerer'):
    attributes = Table(TABLES / f'classes/{name}/attributes.tsv')
    attributes.set(attributes.find('Attribute', 'classAvailabilityFlags'), Value='Hellfire')
    attributes.save()

# ---------- towners: all are dummies, see towners.py for the sprites
towners = Table(TABLES / 'towners/towners.tsv')
towners.rows = [row for row in towners.rows if row[0] not in ('TOWN_COW', 'TOWN_DEADGUY')]
STAND = list(range(12))
SWING = list(range(12, 26))
REST = [0] * 6
ORDERS = {
    # stands around, and now and then tries out a club
    'TOWN_SMITH': STAND * 4 + SWING + STAND * 2 + SWING + SWING,
    'TOWN_HEALER': STAND + REST + STAND[::-1],
    'TOWN_TAVERN': STAND * 2 + REST,
    'TOWN_STORY': STAND + [11] * 10 + STAND[::-1] + REST,
    # can't keep still
    'TOWN_DRUNK': [0, 1, 2, 3, 2, 1, 2, 3, 4, 5, 6, 7, 6, 5, 4, 5, 6, 7, 8, 9, 10, 11] + [0] * 4,
}
SPRITES = {'TOWN_SMITH': 'smith', 'TOWN_HEALER': 'healer', 'TOWN_TAVERN': 'tavern', 'TOWN_STORY': 'story', 'TOWN_DRUNK': 'drunk',
           'TOWN_WITCH': 'witch', 'TOWN_BMAID': 'barmaid', 'TOWN_PEGBOY': 'boy', 'TOWN_FARMER': 'farmer', 'TOWN_COWFARM': 'farmer',
           'TOWN_GIRL': 'barmaid'}
for row in towners.rows:
    kind = row[0]
    order = ORDERS.get(kind, [])
    towners.set(row, animPath=f'towners\\dummies\\{SPRITES[kind]}', animFrames=26 if kind == 'TOWN_SMITH' else 12, animDelay=3,
                animOrder=','.join(map(str, order)))
# Griswold has left his forge for the well
towners.set(towners.find('type', 'TOWN_SMITH'), position_x=62, position_y=68)
towners.save()

# ---------- spells: the same spell with a new name, for less mana
spells = Table(TABLES / 'spells/spelldat.tsv')
spells.set(spells.find('name', 'Charged Bolt'), name='Static Shock', manaCost=5, minMana=3, minIntelligence=20)
spells.save()

# ---------- magic items: one new prefix and suffix, at the end so the ones before keep their numbers
prefixes = Table(TABLES / 'items/item_prefixes.tsv')
prefixes.add(name='Splintering', power='DAMP', **{'power.value1': 25, 'power.value2': 45}, minLevel=3, itemTypes='Weapon,Bow,Staff',
             alignment='Any', chance=3, useful='true', minVal=800, maxVal=1800, multVal=3)
prefixes.save()
suffixes = Table(TABLES / 'items/item_suffixes.tsv')
suffixes.add(name='the crash', power='DAMMOD', **{'power.value1': 3, 'power.value2': 6}, minLevel=3, itemTypes='Weapon,Bow,Staff',
             alignment='Any', chance=3, useful='true', minVal=900, maxVal=1500, multVal=3)
suffixes.save()

# ---------- the unique items of the game: off, as what is left of its equipment no longer leads to them. The rewards of the
# quests stay, the game looks up their base item and has to find it
items = Table(MOD / 'items/itemdat.tsv')
uniques = Table(TABLES / 'items/unique_itemdat.tsv')
REWARDS = ('The Butcher\'s Cleaver', 'The Undead Crown', 'Empyrean Band', 'Optic Amulet', 'Ring of Truth', 'Harlequin Crest', 'Veil of Steel',
           'Arkaine\'s Valor', 'Griswold\'s Edge')
base = {uniques.find('name', name)[uniques.columns.index('uniqueBaseItem')] for name in REWARDS}
column, drop = items.columns.index('uniqueBaseItem'), items.columns.index('dropRate')
for row in items.rows:
    if row[drop] != '0' and row[column] != 'NONE':
        spare = any(r is not row and r[column] == row[column] for r in items.rows)
        if row[column] not in base or spare:
            row[column] = 'NONE'
        else:
            print('keeps its uniques:', row[items.columns.index('name')])
items.save()
