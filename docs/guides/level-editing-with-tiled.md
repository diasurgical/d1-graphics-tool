# Editing levels with Tiled

The Tiled kit lets [Tiled](https://www.mapeditor.org/) open and save the DUN files that Diablo builds its fixed levels
from, such as the quest areas and the town. The kit includes prefabricated stamps and a set of automapping rules that
fill in the details of a level for you, such as wall shadows and tile fixes.

![A Diablo level opened in Tiled](../assets/images/tiled/tiled.png)

The kit doesn't include any of the game's art. This tool exports the tilesets it needs from your copy of the game.

## Setting up

1. **Install Tiled.** Download it from [mapeditor.org](https://www.mapeditor.org/). Use version 1.5 or newer.

2. **Download the kit.** Get `D1GraphicsTool-Tiled-Kit.zip` from the
    [releases page](https://github.com/diasurgical/d1-modding-kit/releases) and extract it anywhere. It is the same
    as the `tiled` folder of this repository.

3. **Export the tilesets.** In this tool, use Tools > Export Tiled Tilesets:
    1. Source: select `DIABDAT.MPQ` with MPQ... (or the folder you extracted it to).
    2. Hellfire: if `hellfire.mpq` is next to `DIABDAT.MPQ`, it is filled in for you. The crypt, the hive and the
        Hellfire version of the town need it. Without it, the town is exported from Diablo and lacks the tiles that
        Hellfire adds, and the crypt and the hive are skipped.
    3. Output folder: select the folder of the kit (the one with `diablo.tiled-project`). The tilesets are written to
        its `tilesets` folder.
    4. Click Export.

    ![The Export Tiled Tilesets dialog after exporting the tilesets into the kit](../assets/images/tiled/export-tilesets.png)

    The export writes the images of the level tilesets (`town_til.png`, `l1_til.png` to `l6_til.png`) and the
    monster and object tilesets (`monsters.png`/`.tsx` and `objects.png`/`.tsx`). The tiles are drawn as they look in
    the game, including the arches of the cathedral and catacombs and the tree tops in town.

    The same is available on the command line:

    ```sh
    D1GraphicsTool convert --tiled DIABDAT.MPQ hellfire.mpq path/to/kit
    ```

## Setting up Tiled

1. **Open the project.** In Tiled, use File > Open File or Project and open `diablo.tiled-project` from the kit. The
    project loads the DUN extension from the `extensions` folder and the automapping rules from `rules.txt`. If DUN
    files are not listed when opening a file, check that Project > Project Properties points to them:

    ![Project Properties with the extensions folder and the automapping rules](../assets/images/tiled/project-properties.png)

2. **Snap to the subtiles.** DUN files place monsters and objects on subtiles, which are half the size of a tile. Go
    to Edit > Preferences > Interface and set Fine grid divisions to `2`:

    ![The Fine grid divisions setting](../assets/images/tiled/fine-grid-divisions.png)

    Then select View > Snapping > Snap to Fine Grid.

If Tiled asks whether to update the number of columns of a tileset when opening a map or tileset, choose No. The DUN
extension finds the tiles by their position in the tileset.

![The message about the number of columns of a tileset](../assets/images/tiled/tileset-columns-message.png)

## Opening a DUN file

The DUN files are in `levels` in DIABDAT.MPQ and in `nlevels` in hellfire.mpq. Extract the ones you want to edit with
an MPQ tool, such as [Ladik's MPQ Editor](http://www.zezula.net/en/mpq/download.html).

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
