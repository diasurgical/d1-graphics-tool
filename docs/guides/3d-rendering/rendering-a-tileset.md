# Rendering a Tileset

This guide turns 3D models of walls and floors into the megatiles of a level: building a few blocks, combining them on
the timeline, cutting the renders into a sheet and making a tileset of it. Read [How Tilesets
Work](../tilesets/how-tilesets-work.md) first, as it explains frames, subtiles and megatiles.

You need Blender 5.0 or later and, from the
[modeling folder](https://github.com/diasurgical/d1-modding-kit/tree/master/modeling), these files:

- `tileset.blend`, a small dungeon of 26 megatiles with the [camera and light](camera-and-light.md) of the game. Use it
    to try the steps below, and replace its blocks with your own.
- `render-tileset.py`, which renders the megatiles and cuts them. It is also included in `tileset.blend`.

![The hero under an arch between two rooms, all made from the blocks of the sample](../../assets/images/3d-rendering/tileset-in-game.png)

## Planning the tileset

The cathedral has 206 megatiles, but you don't have to make that many. Decide first what the level needs.

| What you make | Megatiles | What to know |
| --- | --- | --- |
| A map of your own, as a [DUN file](../levels/editing-dun-files.md) or a [town](../lua/creating-a-town.md#a-map-of-your-own) | Only the ones your map uses | You place every megatile yourself |
| Another look for one of the game's levels | About 37 for the cathedral, with the same numbers. The rest can be [copies](#replacing-the-cathedral) | The game generates the levels, so no programming is needed |
| A new kind of random level | Your choice | Needs a level generator of its own, in the code of the game |

Even for a map of your own, it helps to follow the order of an existing tileset. The sample does: its megatiles 1 to 24
are the ones of the cathedral, so you can compare the two, and a map made for one works with the other.

Export the original as a reference with [Type set to 2.5D
MegaTile](../../getting-started/exporting.md#tilesets), and keep it next to your render.

## The megatile

In `tileset.blend`, one unit is one subtile. That makes a megatile 2 by 2 units, and it lies around the center of the
scene. This is different from the other samples, where one unit is one meter. A hero is about 1.6 units tall here.

![A megatile from above: the V wall runs through the top and left subtiles, the H wall through the top and right ones. The V wall is cut at 45 degrees in the middle of the top subtile](../../assets/images/3d-rendering/tileset-plan.png)

Walls don't stand on the edge between two megatiles. They run through the middle of the subtiles along the two edges at
the back:

- The **vertical** wall (V) runs through the top and left subtiles, along X = -0.5.
- The **horizontal** wall (H) runs through the top and right subtiles, along Y = 0.5.
- Both meet in the middle of the **top** subtile, at (-0.5, 0.5). Corners, ends and pillars stand there.
- The bottom subtile is always floor.

The walls at the front of a room belong to the next megatiles.

Some sizes that work:

| Part | Units | Pixels |
| --- | --- | --- |
| Thickness of a wall | 0.3 to 0.5 | |
| Height of a wall | 2.25 | 88 |
| Highest point that fits in 160 pixels, above the walls | 3.4 | 133 |
| Width of an archway | 1.35 | |

A wall has to repeat every 2 units, or it doesn't join the next one. The same goes for the floor, in both directions.

## Building the blocks

You don't need a model for each megatile. Build the parts once and combine them:

![The blocks of the sample: a wall and an arch in both directions, a pier, a pillar, and the neighbors](../../assets/images/3d-rendering/tileset-blocks.png)

| Block | What it is |
| --- | --- |
| `V wall`, `H wall` | A wall in each direction. They can't be the same render turned around, since the light comes from one side. |
| `V arch`, `H arch` | The same with a passage. |
| `Pier` | The end or the corner of a wall. |
| `Pillar` | A freestanding one. |
| `V neighbor`, `H neighbor` | The walls that come out of the megatiles behind this one. |
| `Floor` | The ground. It is larger than the megatile, so its edges are never seen. |
| `Rock` | The solid ground around the rooms, see [below](#the-rock-around-the-rooms). |

Doors, grates, windows and stairs are further blocks of the same kind.

### Cutting the walls

A wall continues in the next megatile, so it has to stop somewhere. Cut it in the middle of the top subtile, at 45° to
the wall. That is the direction the camera looks in, so the cut is a straight vertical line in the image, and the pieces
of two megatiles join without a seam. Two walls cut like this also form a clean corner.

1. Model the wall longer than needed, so it passes through the top subtile on one side and leaves the image on the
    other.
2. In Edit Mode, select everything and choose Mesh > Bisect. Draw any line, then open the panel in the lower left
    corner.
3. Set the plane point to the middle of the top subtile and the plane normal to (1, 1, 0). Turn on Clear Outer to keep
    the V wall, or Clear Inner to keep the H wall.

Do the same to a copy of the wall and keep the other side: that is the neighbor. Set the origin of all blocks to the
middle of the top subtile, so that they share one location.

### Materials

- Use a few colors, each clearly different from the others. The level has room for [eight ramps of 16
    shades](../palettes/the-palette.md), and every color needs one.
- Don't make things too bright. The walls and floors of the game are at about half brightness, so the heroes and items
    stand out.
- Model the larger stones instead of painting them on. At 45 pixels per unit, an edge that catches the light shows up
    better than a texture.
- Set the color space of image textures to Non-Color. See [Colors](camera-and-light.md#colors) for why.

## Combining them on the timeline

Each megatile has a frame on the timeline: frame 1 is megatile 1. The blocks it uses are moved in front of the camera at
that frame, and the others are parked out of view.

1. Go to the frame of the megatile.
2. Move the blocks it needs to the top subtile, at (-0.5, 0.5, 0), and the others far enough away that their shadow
    doesn't reach it.
3. Add a key for the location (press K and choose Location).
4. Select the keys in the Dope Sheet and set Key > Interpolation Mode to Constant, so the blocks jump instead of
    sliding.
5. Set the end of the frame range to the number of megatiles.

Timeline markers are handy as names. These are the megatiles of the sample:

| Megatile | Blocks |
| --- | --- |
| 1 V wall | V wall, V neighbor |
| 2 H wall | H wall, H neighbor |
| 3 Corner | Pier, both neighbors |
| 4 Both walls | V wall, H wall |
| 5 Both arches | V arch, H arch |
| 6, 7 End of a wall | V wall or H wall, Pier |
| 8, 9 End of an arch | V arch or H arch, Pier |
| 10 | V wall, H arch |
| 11, 12 Arch | V arch, V neighbor or H arch, H neighbor |
| 13 Floor | |
| 14 | V arch, H wall |
| 15 Pillar | Pillar |
| 16, 17 End of a wall that comes from behind | Pier, V neighbor or H neighbor |
| 18 to 24 | Rock with the top of the walls |
| 25, 26 | Floor with the shadow of an arch |

Megatiles 1 to 17 also have the floor. To add one, go to the next free frame and repeat the steps.

### The collections

The script has to know what each object is. Put it in one of these collections:

| Collection | What is in it | What the script does with it |
| --- | --- | --- |
| `Floor` | The ground | Only uses the part inside the megatile |
| `Rock` | The ground around the rooms | The same, 64 pixels higher |
| `Arches` | What the player can walk under | Puts the part over the passage in a [special frame](../tilesets/special-frames.md) |
| `Neighbors` | Walls of the megatiles behind | Only uses their foot, where it stands on this megatile |
| Any other | Walls, piers, pillars | Uses all of it |

### The rock around the rooms

The space between the rooms is filled with solid ground, seen from above. In the cathedral it is 64 pixels higher than
the floor, which is 1.63 units, and hides all but the top of the walls at the front of a room. The megatiles 18 to 24
are walls, corners and ends like the ones above, with `Rock` in place of `Floor`.

The game fills the rest of a cathedral map with megatile 22, so always make that one.

### Shadows

The light comes from the front right, so shadows fall up and to the left, often on the megatile behind. The shadow
of a solid wall is hidden by the wall itself, but one that falls through an arch is seen on the other side. It needs a
floor megatile of its own.

To render one, place a copy of the arch where it would be in the next megatile, 2 units further along X or -Y. Then turn
off Ray Visibility > Camera under Visibility in its Object properties: the arch disappears and the shadow stays. These
are `V arch shadow` and `H arch shadow` in the sample, used by megatiles 25 and 26.

The cathedral has its shadow floors at 139 to 154, and its level generator places them.

## Rendering

1. Set the output path in the Output properties to an empty folder.
2. Open the Scripting workspace and press Run Script (the play button) on `render-tileset.py`.

Or without opening Blender:

```sh
blender -b tileset.blend -o /path/to/output/ -P render-tileset.py
```

You get:

```
output/
  megatiles/     the render of each megatile, to check them
  sheet.png      the flat megatiles, four per row
  specials.png   the special frames, side by side
```

The script also lists which subtiles the special frames belong to:

```
specials.png frame 1: left of 5, left of 8, left of 11, left of 14
specials.png frame 2: right of 5, right of 9, right of 10, right of 12
```

![The first megatiles of the sheet, each as its top, right, left and bottom subtile](../../assets/images/3d-rendering/tileset-sheet.png)

The resolution is 128 by 192: a megatile is 32 pixels higher than its subtiles. For a tileset with subtiles of 256
pixels, like the ones of the town, set it to 128 by 288.

### How a megatile is cut

The rest of this guide doesn't need this, but you do if you use another 3D program, or want to cut something by hand in
a paint program.

![Megatiles 1 and 11 as rendered, and the subtiles cut from them. The arch over the left subtile is in a special frame](../../assets/images/3d-rendering/tileset-cut.png)

The camera shows 128 pixels for the 2.83 units across a megatile, with the middle of it 32 pixels above the bottom
edge. Each subtile is an area of 64 by 160 pixels, with its upper left corner here:

| Subtile | X | Y | Keep above the floor |
| --- | --- | --- | --- |
| Top | 32 | 0 | Everything that belongs to this megatile |
| Right | 64 | 16 | The right half |
| Left | 0 | 16 | The left half |
| Bottom | 32 | 32 | Nothing |

Of the floor, keep the diamond at the bottom: 31 rows that are 4, 8, 12 and so on up to 64 pixels wide, and back to 4.
Everything else becomes transparent.

- Walls that continue into the megatile behind are only kept on the diamond. By hand, erase the right half of the top
    subtile above it for a V wall, and the left half for an H wall.
- The part of an arch over the left or right subtile goes into a special frame, and the subtile only keeps the floor.
    Otherwise the arch would be drawn behind the player.

Everything above the floor in the middle of the megatile goes to the top subtile, so tall things have to stand there or
along the walls. One on the bottom subtile, or in the inner half of the right and left ones, would be drawn behind a
player who is standing behind it. Cut those by hand, or keep them low. Often an
[object](rendering-an-item.md#objects-in-the-dungeon) is the better choice.

## Making the tileset

Convert the sheet on the [command line](../../reference/command-line.md), which also makes a palette from its colors:

```sh
D1GraphicsTool convert output/sheet.png mylevel/mylevel.cel --tiles 26
D1GraphicsTool convert -p mylevel/mylevel.pal --frames 2 output/specials.png mylevel/mylevels.cel
```

The number after `--tiles` is that of the megatiles, and the one after `--frames` that of the special frames. Both were
printed by the script.

To use a palette you already have, choose File > Import > Tileset Sheet and File > Import > Sprite Sheet instead. See
[Creating a Tileset](../tilesets/creating-a-tileset.md#importing-the-sheet).

Then open `mylevel.cel` and go through the megatiles:

![Megatile 4 of the sample in the main window, with the palette made from the sheet](../../assets/images/3d-rendering/tileset-imported.png#only-light)
![Megatile 4 of the sample in the main window, with the palette made from the sheet](../../assets/images/3d-rendering/tileset-imported-dark.png#only-dark)

- The 26 megatiles of the sample use only 42 different subtiles. If you get many more, walls that should be the same
    aren't. Check that each block is at exactly the same place in every megatile.
- If a surface is blotchy, two colors are competing for it. Make the material plainer, or closer to one of the others.
- Try the Light setting to see how it looks further away from the player.

## Setting the properties

A new tileset has no properties yet: players walk through the walls. [Tileset
Properties](../tilesets/tileset-properties.md) explains the flags. Go through the subtiles with the Tiles row and set
them in the Tile properties tab. For the sample:

| Subtiles | What they are | Solid, Block light, Block missile, Transparent | Also |
| --- | --- | --- | --- |
| 2, 4, 7, 11, 12, 20, 37–42 | Floor, also below the arches | None | |
| 1, 13, 17 | Top of a V wall | All | Left masked |
| 3 | Left of a V wall | All | Left masked, Allow trap |
| 5, 14, 21 | Top of an H wall | All | Right masked |
| 6 | Right of an H wall | All | Right masked, Allow trap |
| 9 | Top of both walls | All | Left masked, Right masked |
| 8, 10, 15, 16, 18, 19, 23, 24 | Piers and the top of arches | All | |
| 22 | Pillar | All but Block light | |
| 25–36 | Rock | All | |

In the MegaTile properties tab, set the [automap](../tilesets/tileset-properties.md#automap) of each megatile:

| Megatile | Type | Flags |
| --- | --- | --- |
| 1, 11 | Vertical wall | Vertical Arch for 11 |
| 2, 12 | Horizontal wall | Horizontal Arch for 12 |
| 3, 16, 17 | Corner | |
| 4, 5, 10, 14 | Wall intersection | Arch for the sides that have one |
| 6, 8 | Vertical wall ending | Vertical Arch for 8 |
| 7, 9 | Horizontal wall ending | Horizontal Arch for 9 |
| 13, 25, 26 | None | |
| 15 | Pillar | |
| 18 to 24 | Like 1, 2, 3, 4, 13, 6 and 7 | Dirt |

Save the tileset when you're done. After rendering it again, use [Tileset > Update from
Sheet](../tilesets/updating-from-a-sheet.md) instead of importing it, so you keep all of this.

## Using it in the game

### With a map of your own

Save the files under the names of the tileset they replace in your [mod folder](../../getting-started/mod-setup.md):
`levels/l1data/l1.cel` with its MIN, TIL, SOL and AMP for the cathedral, the special frames as `l1s.cel`, and the
palette as `l1_1.pal` to `l1_4.pal`. Make a map from the megatiles in [Tiled](../levels/editing-dun-files.md).

In a [debug build](../debug-mode/debug-build.md), this takes you to the map `mymod/levels/l1data/myroom.dun`. `1` is the
cathedral, and the last two numbers are where you arrive:

```lua
dev.level.warp.map("levels\\l1data\\myroom", 1, 32, 34)
```

This replaces the cathedral everywhere, so the normal levels don't work until you [complete the
tileset](#replacing-the-cathedral). A
[town](../lua/creating-a-town.md#a-map-of-your-own) can have a tileset of its own next to the others.

The game picks the special frames by the [number of the subtile](../tilesets/special-frames.md#which-subtiles-get-them).
In the cathedral, 12 gets frame 1 and 11 gets frame 2. In the sample they have the same numbers, because its first
megatiles are in the same order. If yours differ, put the arches in the same place in the order, or the frames don't
show up where they should.

### Replacing the cathedral

The level generator of the cathedral uses 100 of the 206 megatiles, and most of those are the same wall or floor with
other bricks, cracks or shadows. These 37 are enough for a complete, if plain, cathedral:

| Megatiles | What they are | In the sample |
| --- | --- | --- |
| 1–24 | Walls, arches, pillar, floor and rock | Yes |
| 25, 26 | A door in a V wall and in an H wall | No |
| 175, 176 | The same doors when they are open | No |
| 57–60 | Stairs down, 2 by 2 megatiles | No |
| 63–66 | Stairs up, 2 by 2 megatiles | No |
| 128 | A lamp | No |

Make these others look the same as one you have:

| Copy of | Megatiles |
| --- | --- |
| 1 V wall | 35, 100, 101, 107, 109, 111, 113, 122, 124, 146 |
| 2 H wall | 36, 97–99, 108, 110, 112, 114–117, 148, 154 |
| 4 Both walls | 27, 37 |
| 11 V arch | 102, 121, 123, 147 |
| 12 H arch | 118, 149, 153 |
| 13 Floor | 61, 62, 67, 68, 104–106, 125, 129, 130, 133–145, 150–152, 162, 163 |
| 18, 19, 21, 23, 24 Rock with walls | 199, 200, 202, 204, 205, in this order |

The generator never places the others, so leave them as floor.

1. Set the end of the frame range to 206 and give the megatiles above their blocks, at the frame with their number.
    Blocks stay where they are until the next key, so a row of the same megatiles needs keys only at its start. Move the
    two shadow floors of the sample away from 25 and 26.
2. Render it, and open the original `l1.cel`. Select your palette, then choose [Tileset > Update from
    Sheet](../tilesets/updating-from-a-sheet.md). This keeps all the properties, and the numbers the game needs for
    doors, stairs and arches. A new import wouldn't.
3. Look at the warnings. The ones about megatiles that are never placed don't matter. A warning about one of the others
    means it differs where the original has the same subtile twice, usually because a block isn't in exactly the same
    place.
4. Megatiles 27, 35, 36 and 37 are grates in the original, which let light and arrows through. If yours are walls,
    turn on Block light and Block missile for subtiles 48, 58 and 62 to 64.
5. Make a sheet of eight [special frames](../tilesets/special-frames.md):

    | Frame | What it is |
    | --- | --- |
    | 1, 2 | The arches, as the script makes them |
    | 4, 5 | Copies of 1, for the arches in megatiles 121 and 123 |
    | 7, 8 | The frames of the open doors, in a V wall and in an H wall |
    | 3, 6 | Not used, leave them empty |

From there you can replace the copies one by one, starting with the ones you see most: the shadows behind the arches
(139 to 154) and some variety in the walls and the floor (162, 163).

Quests need a few more. Without them, these places show floor where a wall should be:

| Quest | Megatiles |
| --- | --- |
| The Butcher | 103, 166–174 |
| The entrance to King Leoric's tomb | 193, 195, 196 |
| The tomb itself | 32, 69–78, 83, 93, 94, 131, 132, 193, 194, 201 |
| Ogden's Sign | 193 |
| Poisoned Water Supply | 80, 81, 83–85, 203, 206 |
| Archbishop Lazarus | 29, 32, 33, 43, 201, 203 |

The other kinds of levels use other numbers.
