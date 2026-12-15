# Editing DUN Files

Diablo stores fixed maps such as the town and quest areas in DUN files. [Set up the Tiled
kit](../../getting-started/mod-setup.md#setting-up-the-tiled-kit) to open and save these maps in
[Tiled](https://www.mapeditor.org/).

![A Diablo level opened in Tiled](../../assets/images/tiled/tiled.png)

## Opening a DUN file

1. In the graphics tool, choose Tools > Export Tiled Tilesets and leave "DUN files" checked. The tool copies the
   maps from `DIABDAT.MPQ` into the kit's `levels` folder, preserving paths such as `levels/l1data/sklkng.dun`.
   Exporting again leaves existing DUN files untouched.
2. In Tiled, choose File > Open File or Project. Open the monster and object tilesets, then the tileset for your
   level. Close any other tilesets first because the extension adds all open tilesets to the map.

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

3. Open the DUN file. For example, `sklkng.dun` uses the cathedral tileset.

The kit's `stamps` folder contains ready-made sections for each level type. Place them with Tiled's Tile Stamps
view. Choose Map > AutoMap to apply the wall shadows and tile corrections in `rules.txt`.

Save the edited map as a DUN file for the game.
