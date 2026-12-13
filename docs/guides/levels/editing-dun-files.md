# Editing DUN Files

Diablo builds its fixed levels, such as the quest areas and the town, from DUN files. With the Tiled kit,
[Tiled](https://www.mapeditor.org/) opens and saves them. The kit includes prefabricated stamps and a set of
automapping rules that fill in the details of a level for you, such as wall shadows and tile fixes.

![A Diablo level opened in Tiled](../../assets/images/tiled/tiled.png)

Set up Tiled and export the tilesets first, see [Setting Up for Modding](../../getting-started/mod-setup.md#setting-up-the-tiled-kit).

## Opening a DUN file

You don't need an MPQ tool to get the DUN files. When you export the tilesets with Tools > Export Tiled Tilesets, keep
"DUN files" checked and the tool copies the DUN files of the game into the `levels` folder of the kit, in the same
folders as in DIABDAT.MPQ (e.g. `levels/l1data/sklkng.dun`). DUN files that are already in the kit are kept, so
exporting again doesn't undo your edits.

Before opening a DUN file, open the monster and object tilesets and the tileset of the level in Tiled (File > Open
File or Project):

| Tileset | Level |
|---------|-------|
| `tilesets/monsters.tsx` | Always |
| `tilesets/objects.tsx` | Always |
| `tilesets/tristram_mega.tsx` | Town |
| `tilesets/cathedral_mega.tsx` | Cathedral |
| `tilesets/catacombs_mega.tsx` | Catacombs |
| `tilesets/caves_mega.tsx` | Caves |
| `tilesets/hell_mega.tsx` | Hell |
| `tilesets/crypt.tsx` | Crypt (Hellfire) |
| `tilesets/hive.tsx` | Hive (Hellfire) |

Then open the DUN file. The extension adds the open tilesets to the map, so keep only the tileset of the level open
next to the monsters and objects. Save as a DUN file to use it in the game.

The `stamps` folder has prefabricated pieces for each level type, for the Tile Stamps view of Tiled. Map > AutoMap
applies the rules of `rules.txt` (shadows and tile fixes) to the map.
