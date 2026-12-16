# Rendering an Item or Object

This guide turns a 3D model into the graphics of an item: the animation of it dropping to the ground and its icon in
the inventory. The [last part](#objects-in-the-dungeon) does the same for the objects of the dungeon, such as chests
and torches. Both are seen from one side only, so they take less work than a [monster](rendering-a-monster.md).

You need Blender 5.0 or later and, from the
[modeling folder](https://github.com/diasurgical/d1-modding-kit/tree/master/modeling), one of these:

- `template.blend`, for a model of your own. It has the [camera and light](camera-and-light.md) of the game.
- `club.blend`, the same with a wooden club, in two scenes: `Drop` and `Icon`. Use it to try the steps below, or to see
    how something is set up.

![Clubs on the floor of the cathedral, one in the inventory and one just placed next to it](../../assets/images/3d-rendering/item-in-game.png)

## What the game expects

| Graphic | Size | Frames | File |
| --- | --- | --- | --- |
| Drop animation | 96×160 | 13 for most items | One CEL per kind of item, in `items` |
| Icon | 28 pixels per inventory slot | 1 | A frame of `data/inv/objcurs.cel` |

[Items and Player Graphics](../sprites/items-and-players.md) lists the files, and which items share them. The club
uses `mace.cel` together with all maces, hammers and flails, and frame 78 of `objcurs.cel` for its icon.

The number of frames is part of the game. If your item uses another file, count the frames of the original. Potions
have 16, mail armor 15 and gold 10.

## Placing the model

1. Open the template and delete Suzanne. Add your model with File > Append or File > Import.
2. Scale it to its real size. One unit is one meter: the club is 0.74 long.
3. Put its origin in the middle, with Object > Set Origin > Origin to Geometry. The item turns around this point.
4. Set the color space of the textures to Non-Color. See [Colors](camera-and-light.md#colors) for why.
5. Pick colors that are close to a ramp of the [shared colors](../palettes/the-palette.md#the-built-in-palette). Items
    show up on every level, so they can't use others. The wood of the club follows the ramp 216–223.
6. Select `Eevee shadow collector` in the Outliner. In the Object properties, open Visibility and turn off Show In >
    Renders. Items have no shadow in the game.

Press Numpad 0 to see the model as the camera does.

## The drop animation

The item is thrown up, turns over and lands. It starts in the air, at about the height of the hero's head.

1. In the Output properties, set the resolution to 96 by 160 and the frame range to 1–13.
2. Go to frame 13. Lay the item down on the floor at the center of the scene, the way it should stay there. Press K and
    choose Location & Rotation.
3. Go to frame 5, raise it to 3.1 meters (Location Z) and add a key for the location.
4. Go to frame 1, lower it to 2 meters and turn it back by one turn or a little more. Add keys for both. The club makes
    one and a quarter: it starts with its head down and ends on its side.
5. In the Graph Editor, select the keys of the rotation and choose Key > Interpolation Mode > Linear, so it keeps
    turning at the same speed.
6. Select the keys of Z Location and set the interpolation to Quadratic. With Key > Easing Type, set the key at
    frame 1 to Ease Out and the one at frame 5 to Ease In. The item slows down as it rises and falls faster and faster.

Play it to check. The template runs at 20 frames per second, the speed of the game.

![Every other frame of the club: it flies up, turns over and lands](../../assets/images/3d-rendering/item-drop.png)

- **The last frame** is what players see most, since the item stays there until someone picks it up. Turn it so that it
    is easy to recognize, and let it touch the floor without sinking in.
- **Stay inside the image.** 96 pixels are 2.4 meters. The club turns in place, so it has plenty of room, but a long
    staff can be cut off at the bottom while it lands.

### Rendering it

1. Set the output path in the Output properties to an empty folder, and the file format to PNG.
2. Choose Render > Render Animation (Ctrl+F12).

You don't need `render-sprite.py`, which is for the eight directions of a monster. From the command line, the scene is
selected with `-S`:

```sh
blender -b club.blend -S Drop -o /path/to/output/drop/ -a
```

### Making the CEL

In the tool:

1. Choose File > New > Sprite.
2. Choose Edit > Frame > Append and select all images of the folder.
3. Click Play to check it.
4. Save it with File > Save As, under the name of the file it replaces: `mymod/items/mace.cel`.

Or on the [command line](../../reference/command-line.md):

```sh
D1GraphicsTool convert output/drop/ mymod/items/mace.cel
```

Both match the colors to the shared ones, unless you select another palette.

## The icon

Icons are drawn from the front, upright and as large as the space in the inventory allows. Keep the camera and the
light of the template, and turn the model towards them.

1. Save the file under another name, so you keep the animation. `club.blend` has both in one file, as two scenes.
2. Remove the animation with Object > Animation > Clear Keyframes.
3. Set the resolution to the [size of the icon](../sprites/items-and-players.md#the-size-of-an-icon), 28 by 84 for the
    club, and the frame range to 1–1.
4. Set the location to 0 for X and Y, and Z to the middle of the image:

    | Height of the icon | Location Z |
    | --- | --- |
    | 28 | 0.03 |
    | 56 | 0.44 |
    | 84 | 0.85 |

5. Set the rotation:

    | The model | X | Y | Z |
    | --- | --- | --- | --- |
    | Stands upright, with its front towards -Y | -30° | 0° | 45° |
    | Lies on the floor, with its top towards +Y | 60° | 0° | 45° |

6. Scale it to fill the image. One meter is 39.4 pixels here, so the club is 29 pixels long and a scale of 2.7 makes it
    79. Leave a few pixels free at the edges.
7. In the view of the camera (Numpad 0), press R to lean it to one side, if you like.
8. Render it as above. The image is `0001.png`.

Then put it in `objcurs.cel`:

1. Open `data/inv/objcurs.cel` with File > Open from MPQ and select `_default.pal` in the Palette panel.
2. Go to the frame of the item, 78 for the club.
3. Choose Edit > Frame > Replace and select the image.
4. Save it as `mymod/data/inv/objcurs.cel`.

![The icon of the club, between those of the mace and the spiked club](../../assets/images/3d-rendering/item-icon.png)

If the icon has another size than the old one, change its line in
[`objcurs-widths.txt`](../sprites/items-and-players.md#the-size-of-an-icon) as well.

This changes the club of the game. To make it a new item, with both graphics in files of their own, see [Adding an
item](../data/items.md#adding-an-item).

## Trying the item

Enable the mod and start a game. In a [debug build](../debug-mode/debug-build.md), this drops a club next to you:

```lua
dev.items.spawn("Club")
```

It picks any item with that name in it, so you may get a spiked club. That one drops with your animation too, but has
an icon of its own.

## Objects in the dungeon

Objects are rendered like items, with these differences:

- **Shadow.** Leave `Eevee shadow collector` on. Objects have a shadow in the game.
- **Size.** Use 96 by 96, the size of most objects, or the size of the one you replace.
- **Position.** Put the point it stands on at the center of the scene, on the floor. It stays there in all frames.
- **Direction.** The front of the model, towards -Y, faces down and to the left. Turn the model by 90° around Z to make
    it face down and to the right.
- **Colors.** An object that is only on one kind of level can use the colors of that level too. Select its palette
    before you add the frames, or use `--palette` on the command line.

What the frames are for depends on the object:

| Kind | Frames | Such as |
| --- | --- | --- |
| Still | One | A pile of skulls |
| Animated | A loop that plays all the time | Torches (9), candles (4) |
| With states | One per look. The game switches from one to the other when the object is used | Chests, weapon racks |
| Breaking | The first is the whole object, the others play once when it breaks | Barrels (9) |

### A single image

Set the frame range to 1–1 and render it. Give each state of an object its own frame on the timeline, and render them
all at once: move or hide the parts, add a key at each frame, and set the interpolation of the keys to Constant.

Chests are like this. Opening one shows no movement, the game goes straight from the closed to the open chest. They
have six frames, in two looks of which the game picks one at random:

| Frame | Faces down left | Frame | Faces down right |
| --- | --- | --- | --- |
| 1 | Closed | 4 | Closed |
| 2 | Open and full | 5 | Open and full |
| 3 | Open and empty | 6 | Open and empty |

An opened chest is shown with frame 3 or 6. The full one isn't used.

### An animation

Set the frame range to the number of frames. For a loop, make the pose one frame after the end the same as at
frame 1: for a torch with 9 frames, put that key at frame 10. The last image then leads back to the first without
showing it twice.

The game shows each frame for the number of ticks in `animDelay`, 1 tick is 50 ms. To see the right speed in Blender
with 2 ticks, set the frame rate in the Output properties to 10.

### Putting it in the game

Make the CEL as [above](#making-the-cel), as one group, for example `mymod/objects/chest1.cel`. If it has the size and
number of frames of the original, that is all.

Otherwise, change the row of the object in [`objdat.tsv`](../sprites/creating-a-sprite.md#objects). These are the
columns for the kinds of objects:

| Object | `flags` has `Animated` | `animDelay` | `animLen` |
| --- | --- | --- | --- |
| `OBJ_CHEST1` | No | `1`, the first frame | `0` |
| `OBJ_BARREL` | No | `1`, the first frame | `9`, the frames of it breaking |
| `OBJ_TORCHL` | Yes | `1`, ticks per frame | `9`, the frames of the loop |

The game decides which frame belongs to which state, so keep the number of frames of objects with states.
