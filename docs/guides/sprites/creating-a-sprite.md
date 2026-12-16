# Creating a Sprite

Monsters, objects and missiles are sprites: frames of equal size, played one after the other. This guide turns your
own frames into one, from a sheet or a folder of images, and puts it in the game.

To change a sprite of the game, see [Editing a Sprite](editing-a-sprite.md). For items and heroes, see [Items and
Player Graphics](items-and-players.md), and for towners, see [Replacing a Towner's
Sprite](../npcs/replacing-a-towner-sprite.md). To only change the colors of a monster, you don't need a new sprite: use
a [TRN file](../palettes/trn-files.md). To make the frames from a 3D model, see [Rendering a
Monster](../3d-rendering/rendering-a-monster.md) and [Rendering an Item or
Object](../3d-rendering/rendering-an-item.md).

## What the game expects

| Sprite | Format | Files |
| --- | --- | --- |
| Monster | CL2 | One per animation, each with 8 groups of frames, one per direction |
| Missile | CL2 | One per direction, or a single one if it looks the same from every side |
| Object | CEL | One, without directions |

DevilutionX also has its own format, CLX, which holds the same frames. It doesn't look for a CLX in place of these
files, so save them as CL2 or CEL. CLX is for the graphics DevilutionX itself adds, such as its
[fonts](../fonts/importing-a-font.md).

### Directions

The first direction faces the viewer, and the others follow clockwise. Most monsters have 8 directions, and missiles
that fly, such as the fireball, have 16:

![The 8 directions of a Fallen One and the 16 of a fireball, numbered](../../assets/images/sprites/directions.png)

In a monster's file, the numbers are the groups. A missile has a file for each number: `fireba1.cl2` to
`fireba16.cl2`. The arrow is the exception, its 16 directions are the 16 frames of `arrows.cl2`.

### The animations of a monster

The last letter of the file name tells which animation it holds:

![One frame of each animation of a Fallen One, with its letter](../../assets/images/sprites/animations.png)

| Letter | Animation | |
| --- | --- | --- |
| `n` | Standing (neutral) | Repeats while the monster waits |
| `w` | Walking | One step, from one tile to the next |
| `a` | Attack | |
| `h` | Getting hit | |
| `d` | Death | The last frame stays on the floor as the corpse |
| `s` | Special | Only for some monsters, such as the war cry of the Fallen Ones |

So the Fallen One with a spear is `phalln.cl2`, `phallw.cl2` and so on, in `monsters/falspear`. Each animation can have
its own number of frames, but within a file every direction has the same number.

## Drawing the frames

A sprite of the game makes a good template for the size and the position of the feet.
[Export](../../getting-started/exporting.md) one that is close to yours.

- **Size.** Give all frames the same size, in all animations of a monster. The game's monsters are 96, 128 or 160
    pixels wide. Leave room for raised weapons and for the shadow on the left.
- **Position.** The game centers the frame on the tile and puts its bottom edge at the tile's lowest corner. The middle
    of the tile is 16 pixels above that edge, so stand the monster around that point.
- **Background.** Keep it transparent. Pixels below 50% opacity become transparent, all others opaque.
- **Colors.** Use the [shared colors](../palettes/the-palette.md#the-built-in-palette), which look the same on every
    level. An object that only appears in one kind of level can use the colors of that level too.
- **Shadow.** The game doesn't draw one, so it has to be in the frames. If yours have none, add it with
    [Fake Sprite Shadows](shadows.md).

Save the animation in one of two ways:

- **A sheet:** one image with a row per direction, and the frames of that direction from left to right, without gaps.
- **A folder:** one image per frame, numbered through all directions: first every frame of direction 1, then those of
    direction 2, and so on.

## Making the sprite

The example is a new monster, the imp, made by recoloring a Fallen One. It stands in 11 frames for each of the 8
directions, 88 in total. They are 128×96 pixels, so its sheet is 1408×768.

### From a sheet

1. Choose File > Import > Sprite Sheet and select the image with Browse.

    ![The Import Sprite Sheet dialog set up for 88 frames in 8 groups](../../assets/images/sprites/import-sheet.png#only-light)
    ![The Import Sprite Sheet dialog set up for 88 frames in 8 groups](../../assets/images/sprites/import-sheet-dark.png#only-dark)

2. Set Frames to the total number of frames, and Groups to the number of directions: 8 for a monster, 1 for an object
    or one file of a missile.
3. Leave Columns at Auto if every direction has its own row. Otherwise, enter the number of frames in a row.
4. Leave Palette empty for the shared colors. For an object that uses level colors, select the palette of the level.
5. Click Import.

    ![The imp after importing its sheet, with 8 groups and 88 frames](../../assets/images/sprites/imported.png#only-light)
    ![The imp after importing its sheet, with 8 groups and 88 frames](../../assets/images/sprites/imported-dark.png#only-dark)

### From a folder of frames

1. Choose File > New > Sprite.
2. Choose Edit > Frame > Append, go to the folder and select all its images. They are added in the order the file dialog
    lists them, so number them with leading zeros: `frame02.png` before `frame10.png`.
3. For a monster, choose Sprite > Regroup Frames and enter 8.

The colors are matched to the palette in the Palette panel. A new sprite starts with the built-in one, which gives it
the shared colors. For an object that uses level colors, open the palette of the level before adding the frames.

### On the command line

The [command line](../../reference/command-line.md) takes both, and is quicker for a monster with six animations:

```sh
# from a sheet
D1GraphicsTool convert impn.png mymod/monsters/imp/impn.cl2 --frames 88 --groups 8
# from a folder, here in natural order: frame2 comes before frame10
D1GraphicsTool convert impn/ mymod/monsters/imp/impn.cl2 --groups 8
# an object with the colors of the cathedral
D1GraphicsTool convert -p l1_1.pal mychest/ mymod/objects/mychest.cel
# the first of the 16 directions of a missile
D1GraphicsTool convert fireball1/ mymod/missiles/fireba1.cl2
```

Without `--palette`, only the shared colors are used.

## Checking and saving

Click Play to see the animation, and go through the groups to check that the directions are in order. The field next to
Play sets how long each frame is shown. A game tick is 50 ms, and most animations show a new frame every tick.

Then choose File > Save As and type the name with its extension, in your [mod
folder](../../getting-started/mod-setup.md#putting-the-mod-in-devilutionx). Save it under the path of a game file, such
as `mymod/monsters/falspear/phalln.cl2`, to replace that one. If yours has the same width and the same number of frames
per direction, you're done. Otherwise, or to keep the original, tell the game about the new sprite.

## Telling the game about it

!!! note "DevilutionX 1.6"
    These tables are the ones of DevilutionX's development version, which will be released as 1.6. In the original
    Diablo and Hellfire they are part of the program.

DevilutionX reads the size and length of each sprite from tables in its `assets/txtdata` folder. Copy the table into
your mod at the same path, e.g. `mymod/txtdata/monsters/monstdat.tsv`, and change the row of the monster, object or
missile. Keep the tabs between the columns.

### Monsters

In `monsters/monstdat.tsv`:

| Column | Value | For the imp |
| --- | --- | --- |
| `assetsSuffix` | The path in `monsters`, without the letter and `.cl2` | `imp\imp` |
| `soundSuffix` | The same for the sounds. Empty means they are next to the sprite, so name the old path to keep its sounds. See [Sounds for a Monster](../sound/monster-sounds.md) | `falspear\phall` |
| `trnFile` | The TRN file it is recolored with. Empty it to see your own colors | |
| `width` | The width of the frames | `128` |
| `hasSpecial` | `true` if there is an `s` file | `true` |
| `frames[6]` | Frames per direction of `n`, `w`, `a`, `h`, `d` and `s`. With 0, the game doesn't load that file | `11,11,13,11,18,13` |
| `rate[6]` | Game ticks each frame is shown, in the same order | `3,1,1,1,1,1` |
| `animFrameNum` | The frame of the attack that hits | `7` |
| `animFrameNumSpecial` | The same for the special animation | `5` |

Several monsters can share a sprite: all four kinds of Fallen One with a spear have `falspear\phall` in their rows. To
add a monster next to the ones of the game, instead of changing one, give the new row to
[`addMonsterDataFromTsv`](../../reference/lua-api.md#monsters) in a Lua script.

### Objects

In `objects/objdat.tsv`, `file` is the name in `objects` without `.cel`, and `animWidth` the width of the frames. The
other two columns depend on `flags`:

| | `animDelay` | `animLen` |
| --- | --- | --- |
| With `Animated`, such as a torch | Game ticks each frame is shown | Number of frames |
| Without it | The frame it starts with, counted from 1 | Frames of the animation that plays when it is used or broken, 0 for most objects |

What an object does with its frames is part of the game, so keep their number and meaning. A chest has two looks, of
which the game picks one at random: frames 1 and 4 are closed, and opening it goes to 3 or 6.

![The six frames of a chest: closed, open with gold and open, from two sides](../../assets/images/sprites/chest-frames.png)

Change every row that uses the file. The chest with a trap, `OBJ_TCHEST1`, has the same `chest1` as `OBJ_CHEST1`.
DevilutionX has room for 65 different object files and uses 62, so you can add up to three new names. To change more
objects than that, replace their files under the original names.

### Missiles

In `missiles/missile_sprites.tsv`:

| Column | Value |
| --- | --- |
| `name` | The name in `missiles`, without the number and `.cl2` |
| `width` | The width of the frames |
| `width2` | Half of what the width is over 64: 16 for 96, 32 for 128 |
| `numFrames` | The number of files, not frames: 16 for a missile with 16 directions. With 1, the name has no number |
| `frameDelay` | Game ticks each frame is shown, for each file |
| `frameLength` | Number of frames, for each file |

The last two always have 16 values. Not every file is a direction: the fire wall has two, for the flames rising and
burning.

## Trying it

Enable the mod and start a game. In a [debug build](../debug-mode/testing-with-the-console.md#fight-safely), go to a
level and call the monster with `dev.monsters.spawn("Fallen One")`.

If the game stops with an error about a missing file, compare the path in the table with the name of the file, letter
included. If the sprite is garbled, the width in the table isn't the one of the frames.
