# Rendering a Tileset

This guide turns 3D models of walls and floors into the megatiles of a level: building a few blocks, combining them on
the timeline, cutting the renders into a sheet and making a tileset of it. Read [How Tilesets
Work](../tilesets/how-tilesets-work.md) first, as it explains frames, subtiles and megatiles.

You need Blender 5.0 or later and, from the
[modeling folder](https://github.com/diasurgical/d1-modding-kit/tree/master/modeling), these files:

- `tileset.blend`, a plain but complete cathedral with the [camera and light](camera-and-light.md) of the game. Use it
    to try the steps below, and replace its blocks with your own.
- `render-tileset.py`, which renders the megatiles and cuts them. It is also included in `tileset.blend`.

![The hero between rooms with doors, grates, a lamp and stairs, all made from the blocks of the sample](../../assets/images/3d-rendering/tileset-in-game.png)

## Planning the tileset

The cathedral has 206 megatiles, but you don't have to make that many. Decide first what the level needs.

| What you make | Megatiles | What to know |
| --- | --- | --- |
| A map of your own, as a [DUN file](../levels/editing-dun-files.md) or a [town](../lua/creating-a-town.md#a-map-of-your-own) | Only the ones your map uses | You place every megatile yourself |
| Another look for one of the game's levels | About 40 for the cathedral, with the same numbers. The rest can be [copies](#the-megatiles-of-the-cathedral) | The game generates the levels, so no programming is needed |
| A new kind of random level | Your choice | Needs a level generator of its own, in the code of the game |

Even for a map of your own, it helps to follow the order of an existing tileset. The sample does: its megatiles have the
numbers of the cathedral, so you can compare the two, and a map made for one works with the other. Doors and stairs only
work with the numbers of the original.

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

![The blocks of the sample: a wall and an arch in both directions, a pier, a pillar, the neighbors, a door, a grate, stairs and a lamp](../../assets/images/3d-rendering/tileset-blocks.png)

| Block | What it is |
| --- | --- |
| `V wall`, `H wall` | A wall in each direction. They can't be the same render turned around, since the light comes from one side. |
| `V arch`, `H arch` | The same with a passage. |
| `Pier` | The end or the corner of a wall. |
| `Pillar` | A freestanding one. |
| `V neighbor`, `H neighbor` | The walls that come out of the megatiles behind this one. |
| `Floor` | The ground. It is larger than the megatile, so its edges are never seen. |
| `Rock` | The solid ground around the rooms, see [below](#the-rock-around-the-rooms). |
| `V grate`, `H grate` | An arch with bars. |
| `V doorway`, `V door` and the same for H | A wall with an opening, and the [door](#doors) in it. |
| `Stairs up`, `Stairs down` | The steps, see [below](#stairs). The `low` walls and piers stand around the ones down. |
| `Lamp` | The stand. The game adds the fire, 1.6 units above the floor. |

Windows and other decorations are further blocks of the same kind.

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
| 25, 26 Door | V doorway, V door, V neighbor or the same for H |
| 27, 35 to 37 Grates | V grate or H grate in place of an arch |
| 57 to 60, 63 to 66 | [Stairs](#stairs) |
| 128 Lamp | Lamp |
| 139 to 154 | Floors and walls with the [shadow](#shadows) of an arch or a pillar |
| 175, 176 Open door | V open doorway, V door, V neighbor or the same for H |

All but the ones with rock also have the floor. The other megatiles up to 206 are copies, or just floor. Blocks stay
where they are until the next key, so a row of the same megatiles needs keys only at its start. The script renders
megatiles with the same blocks only once.

### The collections

The script has to know what each object is. Put it in one of these collections:

| Collection | What is in it | What the script does with it |
| --- | --- | --- |
| `Floor` | The ground | Only uses the part inside the megatile |
| `Rock` | The ground around the rooms | The same, but for the top of the walls |
| `Arches` | What the player can walk under | Puts the part over the passage in a [special frame](../tilesets/special-frames.md) |
| `Doors` | The doors themselves | Uses all of it, and also makes the [sprite](#doors) of the door |
| `Neighbors` | Walls of the megatiles behind | Only uses their foot, where it stands on this megatile |
| Any other | Walls, piers, pillars | Uses all of it |

### The rock around the rooms

The space between the rooms is filled with solid ground, seen from above. Make it as high as the walls, up to just below
the stones on top of them. If more of the wall shows, the ground looks like a place the player could get to. The
megatiles 18 to 24 are walls, corners and ends like the ones above, with `Rock` in place of `Floor`.

It has to look the same everywhere, and repeat every 2 units like the floor.

The game fills the rest of a cathedral map with megatile 22, so always make that one.

### Shadows

The light comes from the front right, so shadows fall up and to the left, often on the megatile behind. The shadow
of a solid wall is hidden by the wall itself, but one that falls through an arch is seen on the other side. It needs a
floor megatile of its own.

To render one, place a copy of the arch where it would be in the next megatile, 2 units further along X or -Y. Then turn
off Ray Visibility > Camera under Visibility in its Object properties: the arch disappears and the shadow stays. These
are the blocks with `shadow` in their name in the sample.

The cathedral has its shadows at 139 to 154, and its level generator places them. Some are on a wall or an arch instead
of the floor.

### Doors

A door needs a megatile for each state, and the game puts it together from several parts:

![The subtiles, door frame and special frame of a closed and an open door](../../assets/images/3d-rendering/tileset-door.png)

- The **closed** door (25, 26) is a wall that happens to have a door in it. `V doorway` is not in the `Arches`
    collection, as nobody can walk through it.
- The **open** one (175, 176) has `V open doorway` in the same place. It is the same mesh, but in `Arches`, so that the
    wall above the player becomes a special frame.
- The door is a block of its own in `Doors`, with its origin at the hinge. For the open door it is turned by 90°, away
    from the camera. Add keys for both location and rotation.

The game draws the door as an object on top, from `objects/l1doors.cel`. The script makes its four frames: the closed
doors in a V and an H wall, then the open ones.

Keep the opening within the middle subtile of the wall, 1 unit wide. The door has to fit in a sprite of 64 pixels, and
the object stands on that one subtile.

### Stairs

Stairs are larger than a megatile. Build them in one piece and use it in each of the megatiles, moved by 2 units so that
every one shows its own part:

![The stairs of the sample with the numbers of their megatiles](../../assets/images/3d-rendering/tileset-stairs.png)

| Megatile | The steps are moved by | Around them |
| --- | --- | --- |
| 57 | | Low walls in both directions |
| 58 | X -2 | Low V wall with its end, H neighbor |
| 59 | Y 2 | End of the low V wall |
| 60 | X -2, Y 2 | End of the low V wall |
| 66 | | V wall and H wall |
| 64 | Y 2 | Corner |
| 63, 65 | Not used | H wall, and an H wall that starts at a pier |

- The **stairs up** go up from the H wall at the front to the one at the back. The wall on their right is the normal
    megatile 6.
- The **stairs down** are a floor with a hole, so they are in the `Floor` collection and replace `Floor`. Make the steps
    flat, 0.1 units high and 0.2 deep: the camera looks down at such an angle that it can't see steeper ones. Low walls
    keep them in view.
- Players and monsters walk around the stairs down, so the walls have to be cut like all the others. Don't put a wall in
    the same piece as the steps.

The game takes the player to the other level from the right subtile of 59 and the top subtile of 64. Keep the way to
them free.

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
  doors.png      the sprite of the doors, side by side
```

The script also lists where the special frames and doors belong:

```
specials.png: 8 frames
specials.png frame 1: left of 5, left of 8, left of 11, left of 14, left of 102, left of 147
specials.png frame 2: right of 5, right of 9, right of 10, right of 12, right of 118, right of 149, right of 153
specials.png frame 4: left of 121
...
```

The game expects some special frames at a fixed number, like 7 and 8 for the open doors of the cathedral. These are set
at the top of the script. Frames 3 and 6 aren't used and stay empty.

To render only a few megatiles while you work on them, change the frame range.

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
- Rock has its diamonds 64 pixels higher, and nothing below them.
- The part of an arch over the left or right subtile goes into a special frame, and the subtile only keeps the floor.
    Otherwise the arch would be drawn behind the player.

Everything above the floor in the middle of the megatile goes to the top subtile, so tall things have to stand there or
along the walls. One on the bottom subtile, or in the inner half of the right and left ones, would be drawn behind a
player who is standing behind it. Cut those by hand, or keep them low. Often an
[object](rendering-an-item.md#objects-in-the-dungeon) is the better choice.

## Making the tileset

### From the original

A tileset with the numbers of the original, like the sample, is best made by updating it. That keeps all the properties,
and the numbers of the subtiles that the game needs for doors, stairs and arches. Convert the sheet on the [command
line](../../reference/command-line.md), with the files of the cathedral [extracted from the
MPQ](../../getting-started/opening-mpq.md) to `levels`. This also makes a palette from the colors of the sheet:

```sh
D1GraphicsTool convert output/sheet.png mylevel/l1.cel --til levels/l1data/l1.til
D1GraphicsTool convert -p mylevel/l1.pal --frames 8 output/specials.png mylevel/l1s.cel
D1GraphicsTool convert -p mylevel/l1.pal --frames 4 output/doors.png mylevel/l1doors.cel
```

To use a palette you already have, open the original `l1.cel`, select the palette and choose [Tileset > Update from
Sheet](../tilesets/updating-from-a-sheet.md). Make the other two with File > Import > Sprite Sheet.

Look at the warnings. Most are about megatiles that are [never placed](#the-megatiles-of-the-cathedral) and don't
matter. A warning about one of the others means it differs where the original has the same subtile twice. That only
matters for doors and stairs, or if it happens a lot: usually a block isn't in exactly the same place everywhere.

Then open `l1.cel` and go through the megatiles:

![Megatile 25 of the sample in the main window, with the palette made from the sheet](../../assets/images/3d-rendering/tileset-imported.png#only-light)
![Megatile 25 of the sample in the main window, with the palette made from the sheet](../../assets/images/3d-rendering/tileset-imported-dark.png#only-dark)

- If a surface is blotchy, two colors are competing for it. Make the material plainer, or closer to one of the others.
- Try the Light setting to see how it looks further away from the player.

Change the [properties](../tilesets/tileset-properties.md) where your walls differ from the original. In the Tile
properties tab, turn on **Block missile** for subtiles 129 and 130 of the sample, the foot of the stairs up. The
original has only floor there, the sample has a pier and steps. See [below](#setting-the-properties) for why.

### With an order of your own

Use `--tiles` with the number of megatiles in the sheet instead of `--til`, here for a sheet of frames 1 to 24:

```sh
D1GraphicsTool convert output/sheet.png mylevel/mylevel.cel --tiles 24
```

See [Creating a Tileset](../tilesets/creating-a-tileset.md#importing-the-sheet) for how to do it in the main window. The
first 24 megatiles of the sample use only 36 different subtiles. If you get many more, walls that should be the same
aren't.

#### Setting the properties

A new tileset has no properties yet: players walk through the walls. [Tileset
Properties](../tilesets/tileset-properties.md) explains the flags. Go through the subtiles with the Tiles row and set
them in the Tile properties tab:

| Subtiles | Solid, Block light, Block missile, Transparent | Also |
| --- | --- | --- |
| Floor, also below the arches | None | |
| Top of a V wall | All | Left masked |
| Left of a V wall | All | Left masked, Allow trap |
| Top of an H wall | All | Right masked |
| Right of an H wall | All | Right masked, Allow trap |
| Top of both walls | All | Left masked, Right masked |
| Piers and the top of arches | All | |
| Pillar | All but Block light | |
| Grates | Only Solid and Transparent | Like the walls, without Allow trap |
| Rock | All | |

The game draws a subtile without Solid and Block missile as a floor, and only expects the diamond at its foot. If
something stands beside it on a subtile you can walk on, like the steps of the stairs, turn on Block missile. Otherwise
it is drawn wrong.

In the MegaTile properties tab, set the [automap](../tilesets/tileset-properties.md#automap) of each megatile:

| Megatile | Type | Flags |
| --- | --- | --- |
| 1, 11 | Vertical wall | Vertical Arch for 11 |
| 2, 12 | Horizontal wall | Horizontal Arch for 12 |
| 3, 16, 17 | Corner | |
| 4, 5, 10, 14 | Wall intersection | Arch for the sides that have one |
| 6, 8 | Vertical wall ending | Vertical Arch for 8 |
| 7, 9 | Horizontal wall ending | Horizontal Arch for 9 |
| 13 | None | |
| 15 | Pillar | |
| 18 to 24 | Like 1, 2, 3, 4, 13, 6 and 7 | Dirt |

Save the tileset when you're done. After rendering it again, use [Tileset > Update from
Sheet](../tilesets/updating-from-a-sheet.md) instead of importing it, so you keep all of this.

## Using it in the game

Save the files under the names of the ones they replace in your [mod folder](../../getting-started/mod-setup.md):

| File | Where it goes |
| --- | --- |
| `l1.cel` with its MIN, TIL, SOL and AMP, and `l1s.cel` | `levels/l1data/` |
| `l1.pal` | `levels/l1data/`, as each of `l1_1.pal` to `l1_4.pal` |
| `l1doors.cel` | `objects/` |

Start a new game and enter the cathedral. In a [debug build](../debug-mode/debug-build.md), this takes you to level 2:

```lua
dev.level.warp.dungeon(2)
```

Open some doors, and take the stairs in both directions.

### A map of your own

Make a map from the megatiles in [Tiled](../levels/editing-dun-files.md). Doors and lamps work in it too, the game adds
them where it finds their subtiles. This takes you to the map `mymod/levels/l1data/myroom.dun`. `1` is the cathedral,
and the last two numbers are where you arrive:

```lua
dev.level.warp.map("levels\\l1data\\myroom", 1, 32, 34)
```

A tileset with only the megatiles of your map replaces the cathedral everywhere, so the normal levels don't work with
it. A [town](../lua/creating-a-town.md#a-map-of-your-own) can have a tileset of its own next to the others.

The game picks the special frames by the [number of the subtile](../tilesets/special-frames.md#which-subtiles-get-them).
In the cathedral, 12 gets frame 1 and 11 gets frame 2. With `--tiles` they have the same numbers if the first megatiles
are in the same order as in the sample. If yours differ, the frames don't show up where they should.

### The megatiles of the cathedral

The level generator of the cathedral uses 100 of the 206 megatiles, and many of those are the same wall or floor with
other bricks or cracks. These are enough for a complete, if plain, cathedral, and the sample has them all:

| Megatiles | What they are |
| --- | --- |
| 1–24 | Walls, arches, pillar, floor and rock |
| 25, 26 | A door in a V wall and in an H wall |
| 175, 176 | The same doors when they are open |
| 27, 35–37 | Grates |
| 57–60 | Stairs down |
| 63–66 | Stairs up |
| 61, 62, 67, 68 | The floor next to the stairs |
| 128–130 | A lamp, and the floor with its shadow |
| 139–154 | Shadows of arches, pillars and grates |

In a tileset with less, the grates can be copies of the walls (1, 2 and 4), and the shadows copies of the floor, wall or
arch they fall on. If a grate is a wall, turn on Block light and Block missile for subtiles 48, 58 and 62 to 64.

Make these others look the same as one you have:

| Copy of | Megatiles |
| --- | --- |
| 1 V wall | 100, 101, 107, 109, 111, 113, 122, 124 |
| 2 H wall | 97–99, 108, 110, 112, 114–117 |
| 11 V arch | 102, 121, 123 |
| 12 H arch | 118 |
| 13 Floor | 104–106, 125, 133–138, 162, 163 |
| 18, 19, 21, 23, 24 Rock with walls | 199, 200, 202, 204, 205, in this order |

The generator never places the others, so leave them as floor.

From there you can replace the copies one by one, starting with some variety in the walls and the floor (162, 163). 121
and 123 are broken arches in the original, with special frames of their own: 4 and 5.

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
