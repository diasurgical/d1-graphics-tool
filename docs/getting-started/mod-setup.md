# Setting Up for Modding

Out of the box, the tool knows the files of retail Diablo and Hellfire: which palette each graphic is shown with, the
monsters and their color variants, and the tiles of the Tiled tilesets. A mod that changes these can tell the tool
about it, and the Tiled kit needs a one-time setup before you can edit levels.

## Loading the game and your mod

A mod for DevilutionX only holds the files it replaces, but the tool needs the files around them: the palettes a
graphic is shown with, and all the levels, monsters and objects for Export Tiled Tilesets. So load your mod together
with the game's MPQs, and the tool sees the files as the game does:

1. Use File > Manage MPQs and add `DIABDAT.MPQ` with Add MPQ... (`hellfire.mpq` is added with it if it's in the same
    folder).
2. Add your mod: its folder with Add Folder..., or `mymod.mpq` with Add MPQ.... It goes to the top of the list, so its
    files are used instead of the game's.

![The Manage MPQs window with a mod over the MPQs of Hellfire and Diablo](../assets/images/getting-started/manage-mpqs.png#only-light)
![The Manage MPQs window with a mod over the MPQs of Hellfire and Diablo](../assets/images/getting-started/manage-mpqs-dark.png#only-dark)

Now open the files of your mod from its folder with File > Open, edit them and save them in place. They are shown with
the palettes of the game, and the Variant dropdown lists the monsters that use them. File > Open from MPQ lists the
files of the game and the mod together, to open a file of the game that your mod doesn't change yet; save it into your
mod folder under the same path (e.g. `monsters/zombie/zombien.cl2`). See [Opening an MPQ](opening-mpq.md) for more.

## Game data of your mod

The tables about the game's files come from a game data file. You only need your own if your mod adds or moves files
that the built-in tables don't cover: a graphic that needs another palette, a new or recolored monster, a tileset with
its arches in other places, or other graphics in the Tiled tilesets. The format is described in
[Game Data](../reference/game-data.md); the steps below go through it part by part.

### Start from a copy

Download the built-in game data that your mod is based on from
[resources/gamedata](https://github.com/diasurgical/d1-modding-kit/tree/master/resources/gamedata): `hellfire.json` for
a mod that includes Hellfire, otherwise `diablo.json`. Save it with your mod, e.g. as `mymod.json`, and give it the
name of your mod:

```json
{
  "name": "My mod",
  ...
}
```

The name shows in the messages of the tool, e.g. when the game data has no special frames for a tileset.

Then pick it in File > Settings under "Game data", with the button next to it:

![The Settings dialog](../assets/images/getting-started/settings.png#only-light)
![The Settings dialog](../assets/images/getting-started/settings-dark.png#only-dark)

The game data applies to the files opened after it is changed, and stays picked until you change it. On the
command line, pass it with `--game-data mymod.json`.

### Palettes

Each entry of `palettes` lists the files it is for, and the palettes and translations to show them with. The first
entry whose files match and whose palettes exist is used, so put the entries of your mod's files above the more general
ones of the game.

A graphic in a folder of the game already gets the palettes of that folder: a new monster under `monsters/` is shown
with the palettes of the dungeons, and a new tile in `levels/l1data/` with those of the cathedral. Add an entry for a
file that needs its own palette, like a new load screen:

```json
{"files": ["gendata/cutmine.cel"], "palettes": ["gendata/cutmine.pal"]},
```

or for a new folder, like a tileset of a new level type:

```json
{"files": ["levels/l7data/*"], "palettes": ["levels/l7data/l7_1.pal", "levels/l7data/l7_2.pal"]},
```

The first palette is the one selected when the file opens, the others are listed in the Palette panel to switch to.
`*` matches any name in the folder, `**` also matches the files of its subfolders.

### Monsters

`monsters` lists every monster type: an `id` that the rest of the game data refers to it by, the `name` shown in the
Variant selector, its graphics, and the translation that recolors them, if any. `sprite` is the path of its CL2 files
without the animation letter and `.cl2`. A new monster, recolored from the zombie, would be:

```json
{"id": "MT_PZOMBIE", "name": "Plague Zombie", "sprite": "monsters/zombie/zombie", "trn": "monsters/zombie/plague.trn"},
```

A monster with graphics of its own points `sprite` to them, e.g. `monsters/ghoul/ghoul` for `monsters/ghoul/ghoula.cl2`
and the other animations. Unique monsters go in `uniqueMonsters`, with the `id` of their monster type and the
translation they add on top of it:

```json
{"type": "MT_PZOMBIE", "name": "Festerface", "trn": "monsters/monsters/eth.trn"},
```

When you open a graphic of a monster, the Variant selector lists every monster and unique monster that uses it, so you
can check that your translations fit the graphic. See [Sprites](main-window.md#sprites) for how it works.

If your mod is based on DevilutionX and has its own monster data (`txtdata/monsters/monstdat.tsv` and
`unique_monstdat.tsv`), you can skip this part: point "Monster variants" in the settings to that folder instead, or to
`assets/txtdata/monsters` of DevilutionX, and the Variant selector lists the monsters from there. The monster tileset
of the Tiled kit is still drawn from the monsters of the game data.

### Special frames

The arches of the dungeons and the tree tops of the town are drawn from a separate CEL, see
[Special frames](exporting.md#special-frames). `specials` lists, for each tileset, which subtiles get which of these
frames. They are used by the 2.5D MegaTile export and the Tiled tilesets.

If your mod changes a tileset so that the arches sit on other subtiles, update its `frames`. Each entry is
`[subtile, frame]`, numbered from 1 as in the main window, with an optional offset as in the
[special frames map](../reference/command-line.md#special-frames):

```json
{"files": ["l1.cel"], "frames": [[12, 1], [71, 1], [11, 2], [253, 3]]},
```

A new tileset with arches gets an entry of its own, e.g. `{"files": ["l7.cel"], "frames": [[20, 1]]}`.

### Tiled tiles

`tiled` lists the tiles of the monster and object tilesets of the Tiled kit. DUN files store monsters and objects by
number, and the DUN extension of the kit finds their tiles by position in these lists. So keep the lists as they are:
same length, same order, and `null` where the original has `null`. What you can change is what each tile shows:

- A monster tile names the monster (`monster`, an `id` of `monsters`), so if your mod gives a monster other graphics or
    a new translation, change them in `monsters` and the tile follows.
- An object tile names the CEL it is drawn from and the frame shown when the object stands in the level (numbered
    from 1). If your mod replaces an object's graphics with a file of another name, or its first frame is not the one
    to show, change `sprite` and `frame`:

    ```json
    {"name": "Small Chest", "sprite": "objects/mychest.cel", "frame": 1},
    ```

The `name` is the name of the tile in Tiled.

## Setting up the Tiled kit

The Tiled kit lets [Tiled](https://www.mapeditor.org/) open and save the DUN files that Diablo builds its fixed levels
from. It doesn't include any of the game's art, so the tilesets are exported from your copy of the game (or your mod).

1. **Install Tiled.** Download it from [mapeditor.org](https://www.mapeditor.org/). Use version 1.5 or newer.

2. **Download the kit.** Get `D1GraphicsTool-Tiled-Kit.zip` from the
    [releases page](https://github.com/diasurgical/d1-modding-kit/releases) and extract it anywhere. It is the same
    as the `tiled` folder of this repository.

3. **Export the tilesets.** In this tool, use Tools > Export Tiled Tilesets:
    1. Source: `DIABDAT.MPQ` (or the folder you extracted it to). The one loaded with File > Manage MPQs is filled in
        for you.
    2. Hellfire: `hellfire.mpq`, filled in from Manage MPQs or if it is next to `DIABDAT.MPQ`. The crypt, the hive and
        the Hellfire version of the town need it. Without it, the town is exported from Diablo and lacks the tiles that
        Hellfire adds, and the crypt and the hive are skipped.
    3. Mod: the folder or MPQ of your mod, filled in if it is at the top of Manage MPQs. Its files are used over the
        ones of the game, so the tilesets show your mod's tiles, monsters and objects, and its DUN files are copied to
        the kit. Leave it empty for the game as it is.
    4. Output folder: select the folder of the kit (the one with `diablo.tiled-project`). The tilesets are written to
        its `tilesets` folder.
    5. Click Export.

    ![The Export Tiled Tilesets dialog after exporting the tilesets into the kit](../assets/images/tiled/export-tilesets.png#only-light)
    ![The Export Tiled Tilesets dialog after exporting the tilesets into the kit](../assets/images/tiled/export-tilesets-dark.png#only-dark)

    The export writes the images of the level tilesets (`town_til.png`, `l1_til.png` to `l6_til.png`) and the
    monster and object tilesets (`monsters.png`/`.tsx` and `objects.png`/`.tsx`). The tiles are drawn as they look in
    the game, including the arches of the cathedral and catacombs and the tree tops in town. It also copies the DUN
    files of the game to the `levels` folder of the kit, ready to open in Tiled. DUN files that are already there are
    kept. The monsters, objects and special frames come from the game data picked in the settings, so pick your
    mod's first.

    The same is available on the [command line](../reference/command-line.md):

    ```sh
    D1GraphicsTool convert --tiled DIABDAT.MPQ hellfire.mpq path/to/kit
    # for a mod, with its game data
    D1GraphicsTool convert --game-data mymod.json --tiled --mod path/to/mymod DIABDAT.MPQ hellfire.mpq path/to/kit
    ```

    Export again whenever your mod changes a tileset, a monster or an object, so Tiled shows the current graphics.

4. **Open the project.** In Tiled, use File > Open File or Project and open `diablo.tiled-project` from the kit. The
    project loads the DUN extension from the `extensions` folder and the automapping rules from `rules.txt`.

    Tiled keeps the extensions of a new project off until you allow them. Click Enable Extensions in the bar at the top
    right:

    ![The bar with the Enable Extensions button](../assets/images/tiled/enable-extensions.png)

    The Project view now also lists the DUN files, under `levels`. If it doesn't, check that Project > Project
    Properties points to the extensions and the rules:

    ![Project Properties with the extensions folder and the automapping rules](../assets/images/tiled/project-properties.png)

5. **Snap to the subtiles.** DUN files place monsters and objects on subtiles, which are half the size of a tile. Go
    to Edit > Preferences > Interface and set Fine grid divisions to `2`:

    ![The Fine grid divisions setting](../assets/images/tiled/fine-grid-divisions.png)

    Then select View > Snapping > Snap to Fine Grid.

6. **Show the stamps.** The `stamps` folder has ready-made pieces such as walls, doors and stairs. They are placed from
    the Tile Stamps view, which is hidden at first and only in the menu while a map is open:
    1. Double-click `example.tmx` in the Project view. If its rooms, monsters and objects show, the tilesets are in the
        right place too.
    2. Select View > Views and Toolbars > Tile Stamps:

        ![The Views and Toolbars menu](../assets/images/tiled/tile-stamps-menu.png)

    3. The view is empty until it knows where the stamps are. Click the folder button at its bottom right (Set Stamps
        Folder) and select `stamps/cathedral` in the kit:

        ![The Tile Stamps view with the stamps of the cathedral](../assets/images/tiled/tile-stamps.png)

    There is a folder for each level type: `tristram`, `cathedral`, `catacombs`, `caves`, `hell`, `crypt` and `hive`.
    Pick another one with the same button when you work on another level. Don't select the `stamps` folder itself, the
    view doesn't look in subfolders.

If Tiled asks whether to update the number of columns of a tileset when opening a map or tileset, choose No. The DUN
extension finds the tiles by their position in the tileset.

![The message about the number of columns of a tileset](../assets/images/tiled/tileset-columns-message.png)

You're now ready to [edit DUN files](../guides/levels/editing-dun-files.md).

## Putting the mod in DevilutionX

DevilutionX loads mods from the `mods` folder in its data folder, the one with `diablo.ini` and the save games:

| System | Data folder |
|--------|-------------|
| Windows | `%APPDATA%\diasurgical\devilution` |
| Linux | `~/.local/share/diasurgical/devilution` |
| macOS | `~/Library/Application Support/diasurgical/devilution` |

A mod is a folder or an MPQ named after the mod, holding its files under the same paths as in the game's MPQs:

```
mods/
  mymod/
    levels/l1data/l1.cel     (with l1.min, l1.til, l1.sol and l1.amp)
    levels/l1data/sklkng1.dun
    lua/mods/mymod/init.lua
    monsters/zombie/plague.trn
    objects/mychest.cel
```

The files of the mod are loaded instead of the game's files with the same path. Leave out the game data JSON of the
tool, the game doesn't read it.

Enable the mod in the game under Settings > Mods. A `mymod.mpq` is listed there by itself. A folder is only listed and
loaded if it has a Lua script at `lua/mods/mymod/init.lua`. For a mod without a script, make it an empty text file.

To share the mod, pack the folder into an MPQ with Tools > Pack Mod to MPQ...: select the folder, and `mymod.mpq` is
written next to it. By default it is compressed as small as DevilutionX can read; for other MPQ tools, pick None under
Settings > Mod packing. A `(listfile)` in the folder selects which files go in, otherwise every file under the folder
does. Files whose names can't be used in an MPQ (not ASCII, or two files in the folder whose names only differ in upper/lower case) and entries of
the listfile that aren't in the folder are listed when it's done. On the command line:

```sh
D1GraphicsTool pack path/to/mymod
```

### Save games and multiplayer

How the mod is installed decides which heroes you can play with it, and whether it works in multiplayer:

| | Folder | MPQ |
|---|--------|-----|
| Heroes | Those of the game | Their own (`.msv`) |
| Multiplayer | No | Yes |

So after packing a mod, your heroes aren't listed while it is enabled; they are back when you turn it off. All packed
mods share the `.msv` heroes, unless the `manifest.ini` of an enabled mod sets another extension with
`saveExtension`. Hellfire does, so together with Hellfire a packed mod uses the Hellfire heroes.

New monsters, objects and levels also need DevilutionX to know about them, in its data files (`txtdata`) or Lua; the
graphics alone only replace what is already there. See [What a Mod Can and Can't Change](what-a-mod-can-change.md) for
what is possible. [First Steps with Lua](../guides/lua/first-steps.md) shows how a
mod gets a script and a `manifest.ini` with its name, and [How Towners Work](../guides/npcs/how-towners-work.md) how
the data of the townspeople is changed.
