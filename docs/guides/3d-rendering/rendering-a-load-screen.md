# Rendering a Load Screen

This guide turns the blocks of a [tileset](rendering-a-tileset.md) into a picture of the place the player is about to
enter. It covers setting up the scene in Blender. [Creating a Load Screen](../fonts/creating-a-load-screen.md) explains
the files of the game and the progress bar, so read that first.

You need Blender 5.0 or later, a paint program such as GIMP and, from the
[modeling folder](https://github.com/diasurgical/d1-modding-kit/tree/master/modeling), `tileset.blend`. It has the room
below in its second scene. Select `Load screen` in the scene list at the top right of the window to see it.

![The load screen in a window of 1600 by 600, with the progress bar at the top](../../assets/images/3d-rendering/load-screen-in-game.png)

## What to show

A level's load screen usually shows the stairs down, as they are the last thing the player saw. The sample replaces
`cutl1d`, the screen of the cathedral, so it has the stairs of the cathedral in the middle.

Plan the picture around these areas:

| Area, in pixels | What to know |
| --- | --- |
| 1366 by 480 | The whole picture, for wide screens |
| The middle 640 by 480 | All that a 640 by 480 screen shows. Everything important has to be in here |
| The [progress bar](../fonts/creating-a-load-screen.md#the-progress-bar) | Keep details like the flames away from it. It is at the top for the cathedral and the catacombs, and at the bottom for the others |

## Building the room

Add a scene with the New Scene button next to the scene list, and choose New. The tileset stays as it is in the other
one. Copy the blocks to the new scene with Object > Link/Transfer Data > Link Objects to Scene, then duplicate them with
Object > Duplicate Linked (Alt+D). The copies share their mesh, so a change to a block shows up everywhere.

Here the blocks can stand next to each other, as nothing is cut into megatiles:

![The room from above, with the camera, what it sees and the lights. The darker area in the middle is the 640 by 480 part](../../assets/images/3d-rendering/load-screen-plan.png)

- **Move in steps of 2 units**, the length of one piece of wall. The floor repeats every 6.
- **Cut the walls in the middle of the piers.** The blocks of the tileset end in a 45° cut, which would show here. The
    sample uses copies that are cut straight at both ends, named `Bay`.
- **Avoid surfaces in the same place.** They give black spots. Where a pier stands over the end of a wall, scale it to
    1.004.
- **Stack two rows of walls** if the camera sees over them. It also makes the room look taller.
- **Put something behind the openings**: some floor, a wall and a light.

### The stairs

The stairs of the tileset are made for the camera of the game. From closer by they need some changes:

- They end at a wall, as the game never shows more. Remove it and let the steps go on below the floor.
- The camera looks at them from above and doesn't see the front of the steps, only their edges. Many small steps then
    look like a grate. The sample stretches them to 1.6 times the depth and 1.2 times the height, so there are fewer.

## The camera

A load screen is a picture and not a part of the level, so it doesn't need the [camera and light of the
game](camera-and-light.md). Use a camera with perspective.

1. Add a camera and make it the one of the scene with View > Cameras > Set Active Object as Camera.
2. In the Output properties, set the resolution to 1366 by 480.
3. In the Object Data properties of the camera, set Lens Unit to Field of View and the field of view to 96°. That is 55°
    for the middle 640 pixels.
4. Place it a bit above the walls, looking down at the stairs. The sample has it at (1.3, -4.5, 3.75), turned by about
    60° on X.

In Render properties > Color Management, set View Transform to Raw, as in the other scene. The stones then keep the
colors of the tileset.

## The light

Set the render engine to Cycles, for soft shadows and light that bounces off the walls. Turn the color of the world to
black, so that all light comes from the lamps.

| Light in the sample | What it does |
| --- | --- |
| `Fire`, two point lights | Light the room from just above the flames |
| `Over the steps`, a spot light | Comes from the front, lower than the camera, so that every step throws a thin shadow on the next |
| `From below` | A red glow at the bottom of the stairs |
| `Behind the arch`, `Behind the grate` | Show that there is more behind the openings |
| `Player` | A weak light near the camera, so the front isn't black |

The game draws the fire of its lamps itself, so the tileset has none. The sample has a simple flame with an Emission
material.

A light this close makes the bowl of the lamp white. To leave an object out, use Light Linking in the Object properties
of the light, under Shading: make a collection of what it should fall on. `Over the steps` only lights the steps in the
same way.

## Fading out the edges

On screens larger than the picture, the game fills the rest with black. A vignette that gets black at all four edges
hides where the picture ends. The sample does it in the compositor:

![The nodes of the vignette](../../assets/images/3d-rendering/load-screen-vignette.png)

1. Image Coordinates gives the position of every pixel. Its Normalized output goes from 0 to 1 across the image.
2. Ping-Pong turns it into the distance to the nearest edge. The scale is 0.5, the middle of the image.
3. Map Range with Smooth Step turns that into a brightness. From Max is how far the fade reaches in: 0.125 is 170
    pixels at the sides, and 0.16 is 77 at the top and bottom.
4. The two are multiplied with each other, and then with the picture.

You can copy these nodes to your own file, or darken the edges in a paint program. Just make sure that the outermost
pixels are black.

## Rendering

Choose Render > Render Image (F12), then Image > Save As in the window that opens. The command line makes the same
image, as `0001.png`:

```sh
blender -b tileset.blend -S "Load screen" -o /path/to/output/ -f 1
```

While you work on it, lower Render properties > Sampling > Render > Max Samples to 64. The sample uses 1024 for the
final image.

## Making the files

Make both files from one reduced image, so that they have the same colors:

1. Open the render in GIMP. Choose Image > Mode > Indexed, with a maximum of 256 colors and Floyd-Steinberg dithering.
    Without dithering, the dark areas and the fade get visible steps.
2. Check in Windows > Dockable Dialogs > Colormap that index 0 is black.
3. Export it as `wide.png`.
4. Choose Image > Canvas Size, set it to 640 by 480, press Center and set Resize Layers to All Layers. Export it as
    `cutl1d.pcx`.
5. Open `cutl1d.pcx` in the tool. [Free the color of the progress
    bar](../fonts/creating-a-load-screen.md#making-a-load-screen), choose one that stands out from the picture, and save
    `gendata/cutl1d.pal` and `gendata/cutl1d.cel` in your mod folder.
6. Make `gendata/cutl1dw.clx` from `wide.png`, with the palette you just saved. See [Wide
    screens](../fonts/creating-a-load-screen.md#wide-screens).

Don't leave out the last one. DevilutionX comes with wide versions of the original screens, and would show the sides of
the old picture next to yours.

## Trying it

Take the stairs from level 1 to level 2, or use this in a [debug build](../debug-mode/debug-build.md):

```lua
dev.level.warp.dungeon(2)
```

Try it in a window of 640 by 480, and in one larger than the picture to check the edges.
