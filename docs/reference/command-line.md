# Command Line

`D1GraphicsTool convert [options] <input>... <output>` converts without opening the GUI, run `D1GraphicsTool convert --help` for all options.

```sh
# folder of frames (natural order) to a CL2 with 8 directions
D1GraphicsTool convert -p town.pal frames/ monster.cl2 --groups 8
# sheet with one row per direction to a CLX
D1GraphicsTool convert -p town.pal sheet.png monster.clx --frames 64 --groups 8
# sprite to a folder of PNGs, a sheet (one row per group) or an animated GIF
D1GraphicsTool convert -p town.pal monster.cl2 frames/
D1GraphicsTool convert -p town.pal monster.cl2 sheet.png
# tileset to a sheet of flat tiles and back, keeping the subtile numbering of the original TIL
D1GraphicsTool convert -p town.pal town.cel tiles.png
D1GraphicsTool convert -p town.pal tiles.png new/town.cel --til town.til
# sheet of flat tiles to a new tileset with deduplicated frames and subtiles
D1GraphicsTool convert -p town.pal tiles.png new/town.cel --tiles 128
# the same with a palette made from the colors of the sheet (new/town.pal)
D1GraphicsTool convert tiles.png new/town.cel --tiles 128
# tileset to a sheet of 2.5D tiles with the arches drawn in, e.g. for a tileset in Tiled
D1GraphicsTool convert -p l1.pal l1.cel l1_til.png --isometric --specials l1s.cel --columns 16
# every tileset of the Tiled kit, written into its tilesets folder, and the DUN files of the game copied into the kit
D1GraphicsTool convert --tiled DIABDAT.MPQ hellfire.mpq tiled/
# the same for a mod (a folder or an MPQ), whose files are used over the ones of the game
D1GraphicsTool convert --tiled --mod mymod/ DIABDAT.MPQ hellfire.mpq tiled/
# only the monster tileset of the Tiled kit (monsters.png and monsters.tsx), from the extracted DIABDAT.MPQ
D1GraphicsTool convert -p l1.pal --monsters diabdat/ monsters.png
# only the object tileset of the Tiled kit (objects.png and objects.tsx), from the extracted DIABDAT.MPQ
D1GraphicsTool convert -p l1.pal --objects diabdat/ objects.png
# every graphic of the extracted DIABDAT.MPQ as images, each with the palette the game uses for it
D1GraphicsTool convert --all diabdat/ images/
# the same straight from the MPQ (also works for --monsters and --objects)
D1GraphicsTool convert --all DIABDAT.MPQ images/
```

`pack` packs a mod folder into an MPQ, by default named after the folder and next to it. A `(listfile)` in the folder
selects the files, otherwise every file under it is packed:

```sh
# as small as DevilutionX can read
D1GraphicsTool pack mymod/
# without compression, for other MPQ tools, to a given file
D1GraphicsTool pack --compression compatible mymod/ build/mymod.mpq
```

## Videos

`video` makes a Smacker video (`.smk`), the format of the game's cutscenes, from a video or a folder with an image per
frame:

```sh
# a video with its sound
D1GraphicsTool video intro.mp4 mymod/gendata/diablo1.smk
# rendered frames (natural order) at 24 frames per second, with a sound file
D1GraphicsTool video --fps 24 --sound intro.wav frames/ mymod/gendata/diablo1.smk
# smaller, in size and in quality
D1GraphicsTool video --size 320x240 --quality 50 intro.mp4 mymod/gendata/diablo1.smk
```

Videos, and sound that isn't a WAV file, are read with [FFmpeg](https://ffmpeg.org/), which has to be installed. Folders
of frames with a WAV file work without it.

- **Frame rate.** 15 by default, like the videos of the game. It has to be a whole number. A video is converted to it,
    but for a folder it must be the rate the frames were rendered at, or the sound won't fit.
- **Size.** Pictures over 640x480 are scaled down to fit, unless you give another size with `--size`. The game scales the
    video to the screen. The original videos are 320 pixels wide.
- **Colors.** Each scene gets a palette of its own, of up to 255 colors. The colors in between are made with dithering,
    which `--no-dither` turns off.
- **Quality.** From 1 to 100, 75 by default. The original intro takes about 9 MB at that setting, instead of 12 MB. Large
    pictures where everything moves take the most space.

[Replacing the Intro](../guides/videos/replacing-the-intro.md) lists the videos of the game and has a complete example.

## Special frames

The game draws some frames of a separate CEL (`l1s.cel`, `l2s.cel`, `l5s.cel`, `towndata/towns.cel`) over some subtiles: the arches of the doorways in the dungeons and the tree tops in town. `--specials` draws them into the exported tiles. Which subtiles get which frame is listed in the [game data](game-data.md) for the tilesets of the game, picked by the name of the tileset (`town`, `l1`, `l2` or `l5`). For other tilesets, pass a map with `--specials-map`:

```sh
D1GraphicsTool convert -p mylevel.pal mylevel.cel tiles.png --isometric --specials mylevels.cel --specials-map mylevel_specials.txt
```

In the GUI, the "Special frames" option of the 2.5D MegaTile export does the same, and takes the map under "Special map".

The map has one entry per line, `<subtile> <frame>`, numbered from 1 as in the GUI. A `#` starts a comment. Add `<dx> <dy>` to draw the frame over the subtile at that offset instead. +x is down-right on screen and +y is down-left. The game uses offsets for the arches over the catacomb passages. The cathedral's map would start like this:

```
# subtile  frame
12  1   # frame 1 is drawn over every use of subtile 12
11  2
253 3
```

The catacombs' arches over passages use offsets:

```
132 2 0 1   # subtile 132 puts frame 2 on the subtile below-left of it
132 1 0 2   # and frame 1 on the one after that
```

Frames that would land on a neighbouring tile are left out, as a single tile can't show them.
