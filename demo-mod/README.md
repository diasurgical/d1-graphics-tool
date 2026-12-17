# The Crash-Test Cathedral

The demo mod of the Diablo Modding Kit, for [DevilutionX](https://github.com/diasurgical/devilutionX) 1.6. Crash test dummies have moved into the cathedral, and into Tristram. It has an example of nearly everything the [guides](https://diasurgical.github.io/d1-modding-kit/) teach. [The Demo Mod](../docs/guides/the-demo-mod.md) goes through it from start to finish.

- `crashtest` is the mod, without the music, the intro, the main menu and the load screens. These are added when it is built, as they are much smaller in `source`.
- `source` has those, and what else the mod is made from.

To only take a look at the finished mod, [open](../docs/getting-started/opening-mpq.md) the `crashtest.mpq` of a [release](https://github.com/diasurgical/d1-modding-kit/releases). It has all the files.

## Building it

```sh
python source/scripts/build.py <D1GraphicsTool> <output folder>
```

This needs Python 3.9 or later with Pillow and numpy, and ffmpeg. The output is the mod as a folder and as `crashtest.mpq`, ready to [put in DevilutionX](../docs/getting-started/mod-setup.md#putting-the-mod-in-devilutionx).

## The sources

| In `source` | What it is | Becomes |
| --- | --- | --- |
| `pictures` | The main menu and the load screens, in their final colors | `ui_art/mainmenu*`, `gendata/cut*`, `workshopload.*` |
| `intro.mp4` | The intro | `gendata/diablo1.smk` |
| `scripts/music.py` | Composes the music | `music` |
| `maps` | The maps for Tiled: the Poisoned Water Supply, the Workshop and the arena | `foulwatr.dun`, `workshop.dun`, `church.dun` |
| `blender` | The clubs, and scripts that build the scenes of the loose head and the load screens from the files in [`modeling`](../modeling) | `data/inv/dummies`, `items/dummies`, `pictures` |
| `fonts` | The fonts of the menu | `fonts`, the logo |
| `default.pal` | The palette the sprites are drawn with | |

The dummy is [`modeling/mannequin.blend`](../modeling), the cathedral and its load screen are in `tileset.blend`, and the menu, the logo and the intro in `menu.blend`. The [guides](https://diasurgical.github.io/d1-modding-kit/guides/the-demo-mod/) show how a render becomes a file of the game.

The other scripts made the tables, the colors, the towners and the maps in `crashtest`. They are not part of the build. Run one to change what it makes, the instructions are at the top. It overwrites what you have changed by hand.

## Opening the maps in Tiled

1. [Set up the Tiled kit](../docs/getting-started/mod-setup.md#setting-up-the-tiled-kit).
2. Copy the `.tmx` files to the folder of the kit, and `maps/tilesets/crashtest.tsx` to its `tilesets`.
3. Make the picture of the tileset:

    ```sh
    D1GraphicsTool convert --isometric --columns 16 --specials crashtest/levels/l1data/l1s.cel -p crashtest/levels/l1data/l1_1.pal crashtest/levels/l1data/l1.cel <kit>/tilesets/crashtest.png
    ```

4. Open the maps from the project. File > Export As saves them as DUN.

`maps.py` draws the maps anew, so it overwrites what you change in them.

## Credits and licenses

The mod has no files of the original game. Everything is made for it and under the [license of the kit](../LICENSE.md), apart from:

| What | From | License |
| --- | --- | --- |
| The menu fonts and the logo | [New Rocker](https://fonts.google.com/specimen/New+Rocker) and [Germania One](https://fonts.google.com/specimen/Germania+One) | SIL Open Font License 1.1, the texts are in `source/fonts` |
| The tables in `txtdata` | [DevilutionX](https://github.com/diasurgical/devilutionX), changed for the mod | Sustainable Use License 1.0 |
| The wood in the sounds of the dummies and the intro | Recordings from [SoundDino](https://sounddino.com), cut and mixed | Royalty-free, no attribution needed |

Colors 128 to 255 of the palettes are those of the game, as its own sprites are shown with them too.
