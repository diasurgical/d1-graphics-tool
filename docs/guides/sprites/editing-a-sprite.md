# Editing a Sprite

This guide changes a sprite that already exists: single frames, whole directions, or the size of every frame. To make
one from scratch, see [Creating a Sprite](creating-a-sprite.md). To change colors only, see [Working with TRN
Files](../palettes/trn-files.md).

## Before you start

**Pick the way to edit.** To fix a few frames, replace them in the open sprite as described below. To change most of
them, [edit a sheet](#editing-many-frames-at-once) instead.

**Select the right palette.** New frames are matched to the colors in the Palette panel. A monster opens with the
palette of the cathedral, so its new pixels could get colors that look different on other levels.

- For monsters, heroes, items, missiles and towners, select `_default.pal` in the Palette panel. It only has the
    [shared colors](../palettes/the-palette.md#the-built-in-palette).
- For an object that uses level colors, select the palette of its level.

Leave Translation and Unique translation at `_null.trn`.

## Single frames

Go to a frame and choose one of these in Edit > Frame, or right-click the view:

| Command | Result |
| --- | --- |
| Insert | Adds images before the current frame, in the same group |
| Append | Adds images at the end of the last group |
| Replace | Puts one image in place of the current frame |
| Delete | Removes the current frame. When a group has no frames left, it is removed too |

Insert and Append take several images at once, in the order the file dialog lists them, and every frame of an animated
GIF. Dropping images on the view inserts them.

Use images of the same size as the other frames. The tool accepts any size, but the game expects one width for the
whole file. The [item graphics](items-and-players.md#item-icons) are the exception.

### Adding a frame at the end of a direction

Append only reaches the last group. To add frames at the end of another one:

1. [Export](../../getting-started/exporting.md) the last frame of the group as a PNG.
2. With that frame still selected, choose Insert and add the exported image followed by your new frames.
3. Go to the old last frame, now after the new ones, and choose Delete.

The game plays the same number of frames in every direction, so do this for all 8 directions of a monster or a hero.

## Groups

The Sprite menu changes the groups, which are the directions of a monster or a hero.

![The Sprite menu](../../assets/images/sprites/sprite-menu.png#only-light)
![The Sprite menu](../../assets/images/sprites/sprite-menu-dark.png#only-dark)

| Command | Result |
| --- | --- |
| Insert Frame Group | Adds images as a new group before the current one |
| Append Frame Group | Adds images as a new group at the end |
| Regroup Frames | Divides all frames into the number of groups you enter |

To redraw one direction, go to it, choose Insert Frame Group and select its new frames. Then go to the old group, now
the next one, and delete its frames one by one until the group is gone.

Regroup Frames makes all groups equally long, whatever they were before, and only works if the frames can be divided
evenly. Enter 1 to join them into a single group. Undo doesn't cover it. Save before you regroup, and don't undo
earlier steps after it.

## Resizing the frames

Sprite > Resize Frames adds transparent space around every frame of the file, for example to make room for a longer
weapon. Negative numbers cut pixels off. It doesn't scale the picture.

![Resize Frames set up to make every frame 32 pixels wider](../../assets/images/sprites/resize-frames.png#only-light)
![Resize Frames set up to make every frame 32 pixels wider](../../assets/images/sprites/resize-frames-dark.png#only-dark)

The game centers the frame on the tile and puts its bottom edge at the tile's lowest corner. To keep the sprite in
place:

- Add the same number of pixels on the left and the right.
- Add height at the top. Space at the bottom lifts the sprite off the ground.

A new width also has to be entered in the [table the game reads](#saving). For a monster, one width applies to all of
its animations, so resize each file the same way.

## Editing many frames at once

For larger changes, export the sprite as a sheet, paint on it, and import it again. With `_default.pal` selected, the
pixels you leave alone come back exactly as they were, as long as the sprite only uses the shared colors.

1. Choose File > Export with Format PNG, File(s) One and Placement Grouped. You get a sheet with one row per
    direction.
2. Edit it. Keep its size and the transparent background.
3. Choose File > Import > Sprite Sheet and enter the numbers of frames and groups of the original.

On the [command line](../../reference/command-line.md):

```sh
D1GraphicsTool convert phalln.cl2 phalln.png
D1GraphicsTool convert phalln.png mymod/monsters/falspear/phalln.cl2 --frames 88 --groups 8
```

To add frames to every direction, make the sheet wider and add them at the end of each row. Enter the new total when you
import it.

## The clipping header

A clipping header at the start of a frame lets the game skip rows that are off the screen. The tool handles it when you
save:

- **CEL:** Sprite > Include Header decides. It is ticked for a new sprite, and shows what was found for one you open.
    Leave it as it is when you edit a game file.
- **CL2:** always has one, whatever Include Header says.
- **CLX:** stores the size of the frame instead.

There is nothing to optimize in a sprite. Tileset > Optimize Frames is about the [frame
encoding](../tilesets/tileset-properties.md#frame-encoding) of tilesets.

## Saving

Click Play and go through the groups to check the result. Then use File > Save As to save it in your [mod
folder](../../getting-started/mod-setup.md#putting-the-mod-in-devilutionx), under the path of the original.

The game doesn't read the width or the number of frames from the file. If you changed either, update it where the game
keeps it:

| Sprite | Where |
| --- | --- |
| Monster | [`monstdat.tsv`](creating-a-sprite.md#monsters) |
| Object | [`objdat.tsv`](creating-a-sprite.md#objects) |
| Missile | [`missile_sprites.tsv`](creating-a-sprite.md#missiles) |
| Towner | [`towners.tsv`](../npcs/how-towners-work.md) |
| Hero | [`sprites.tsv` and `animations.tsv`](items-and-players.md#size-and-length) |
| Item on the ground | Part of the program, so keep both as they are |
