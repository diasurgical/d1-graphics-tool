# Setting Up for Modding

Out of the box, the tool knows the files of retail Diablo and Hellfire: which palette each graphic is shown with, the
monsters and their color variants, and the tiles of the Tiled tilesets. A mod that changes these can tell the tool
about it, and the Tiled kit needs a one-time setup before you can edit levels.

## Game data of your mod

The tables about the game's files come from a game data file. If your mod adds or changes palettes, monsters or tiles,
make a copy of the built-in one, edit it and pick it in the settings under "Game data". If your mod is based on
DevilutionX, you can also point "Monster variants" in the settings to its monster data folder (`assets/txtdata/monsters`), so the Variant selector offers the
monsters your mod defines.
The format of the file is described in [Game Data](../reference/game-data.md).

## Setting up the Tiled kit

The Tiled kit lets [Tiled](https://www.mapeditor.org/) open and save the DUN files that Diablo builds its fixed levels
from. It doesn't include any of the game's art, so the tilesets are exported from your copy of the game (or your mod).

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

    ![The Export Tiled Tilesets dialog after exporting the tilesets into the kit](../assets/images/tiled/export-tilesets.png#only-light)
    ![The Export Tiled Tilesets dialog after exporting the tilesets into the kit](../assets/images/tiled/export-tilesets-dark.png#only-dark)

    The export writes the images of the level tilesets (`town_til.png`, `l1_til.png` to `l6_til.png`) and the
    monster and object tilesets (`monsters.png`/`.tsx` and `objects.png`/`.tsx`). The tiles are drawn as they look in
    the game, including the arches of the cathedral and catacombs and the tree tops in town. It also copies the DUN
    files of the game to the `levels` folder of the kit, ready to open in Tiled. DUN files that are already there are
    kept.

    The same is available on the [command line](../reference/command-line.md):

    ```sh
    D1GraphicsTool convert --tiled DIABDAT.MPQ hellfire.mpq path/to/kit
    ```

4. **Open the project.** In Tiled, use File > Open File or Project and open `diablo.tiled-project` from the kit. The
    project loads the DUN extension from the `extensions` folder and the automapping rules from `rules.txt`. If DUN
    files are not listed when opening a file, check that Project > Project Properties points to them:

    ![Project Properties with the extensions folder and the automapping rules](../assets/images/tiled/project-properties.png)

5. **Snap to the subtiles.** DUN files place monsters and objects on subtiles, which are half the size of a tile. Go
    to Edit > Preferences > Interface and set Fine grid divisions to `2`:

    ![The Fine grid divisions setting](../assets/images/tiled/fine-grid-divisions.png)

    Then select View > Snapping > Snap to Fine Grid.

If Tiled asks whether to update the number of columns of a tileset when opening a map or tileset, choose No. The DUN
extension finds the tiles by their position in the tileset.

![The message about the number of columns of a tileset](../assets/images/tiled/tileset-columns-message.png)

You're now ready to [edit DUN files](../guides/levels/editing-dun-files.md).
