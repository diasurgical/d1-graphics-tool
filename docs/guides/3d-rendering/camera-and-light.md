# Camera and Light

To make a 3D model fit in with the game's own graphics, render it from the same angle, at the same scale and in the
same light. This page has the numbers for any 3D program. If you use Blender, start from the
[template](#the-blender-template), which has all of it set up.

![The directions of the camera and the light, from above and from the side](../../assets/images/3d-rendering/camera-and-light.png)

## Camera

Use an orthographic (parallel) camera, without perspective.

| Setting | Value |
| --- | --- |
| Projection | Orthographic |
| Height above the horizon | 30°, looking down |
| Rotation | 45° to the grid the walls follow |

Programs that measure the tilt from straight down, like Blender, need 60° instead of 30°. This angle turns a square
on the ground into a diamond twice as wide as it is high, the shape of the game's floor tiles.

## Scale

Set the scale from the size of a [subtile](../tilesets/how-tilesets-work.md) in your scene. A subtile is 64 pixels
wide on screen and 32 high, a megatile 128 by 64.

| What you have | Pixels per unit |
| --- | --- |
| A subtile is *s* units along its side | 45.25 / *s* |
| A megatile is *s* units along its side | 90.51 / *s* |
| People in real size, with 1 unit as 1 meter | 39.4 |

The last one is the scale of the Blender template. A person of 1.8 meters becomes about 60 pixels tall, like the
warrior, and the side of a subtile is 1.15 meters.

Most programs set the size of an orthographic view in units. Divide the size of the image by the pixels per unit: at
39.4 pixels per unit, an image 128 pixels high shows 3.25 units. When you change the size of the image, change the
view with it, or the model is scaled too.

Upright things look shorter from this angle: one unit of height covers 0.866 times the pixels per unit.

## Position in the frame

For sprites, put the point the model stands on in the middle of the frame, 13 pixels above the bottom edge. The
game's own sprites vary by a few pixels. Keep the point in the same place in every animation, or the character jumps
when it changes from one to the next.

Shift the view to get there (called lens shift, film offset or similar) rather than tilting the camera.

## Light

Use a single light with parallel rays, such as a sun or directional light, and an even ambient light.

| Setting | Value |
| --- | --- |
| Direction | 22.6° to the right of the camera, seen from above |
| Height above the horizon | 50.3° |
| Shadows | On, with hard edges |
| Ambient light | 0.228 times the strength of the light |
| Bounced light, ambient occlusion | Off |

As vectors from the model towards the camera and the light, with the walls along the X axis and the other horizontal
axis:

| | Camera | Light |
| --- | --- | --- |
| Z is up (Blender, 3ds Max) | (0.612, -0.612, 0.5) | (0.590, -0.243, 0.770) |
| Y is up (Maya, Godot) | (0.612, 0.5, 0.612) | (0.590, 0.770, 0.243) |

The light belongs to the camera. To render another direction, rotate the model, or rotate the camera and the light
around it together.

## Colors

The game's graphics come from a time before color management. The light was multiplied directly with the colors of the
texture:

> color = texture color × (0.228 + cos *a*)

Here *a* is the angle between the surface and the light: 0° for a surface that faces it. In the shadow, or facing
away, only the 0.228 is left. With these values level ground gets exactly the color of its texture.

Current programs convert the textures to linear colors, calculate the light and convert the result back, which makes
the sides of things too bright. Turn off both conversions:

- Load textures as raw or non-color data.
- Render without a view transform or tone mapping, called Raw, None or similar.

Set the strength of the light so that level ground keeps the color of its texture. The number differs between
programs. In Blender it is π for the sun, with 0.228 as the color of the world.

## Checking your setup

Render a cube with sides of one subtile on a flat floor, both matte with the gray (200, 200, 200), and compare it
with this one:

![A gray cube with the brightness of each side, 64 pixels wide and 39 pixels high](../../assets/images/3d-rendering/reference-cube.png)

| Surface | Brightness |
| --- | --- |
| Top and floor | 200 |
| Right side | 164 |
| Left side | 94 |
| Shadow | 46 |

- If the sides differ but the top is right, the colors are still being converted.
- If the shadow falls to another side, the light doesn't follow the camera or an axis is flipped.
- If the cube isn't 64 pixels wide, check the [scale](#scale).

## Transparency and shadows

Render on a transparent background. The game has no partial transparency: when you import the images, pixels below
50% opacity become transparent and the others opaque.

Sprites carry their shadow in their own frames, as [solid black](../sprites/shadows.md#the-color). Let the model cast
its shadow on a floor that is itself invisible, often called a shadow catcher, and make the shadow black at full
opacity.

The sprites of the game have a [fake shadow](../sprites/shadows.md) instead, which is shorter: 40 pixels of height
give a shadow about 13 pixels up and 10 to the left, and a rendered one about 18 up and 15 to the left. Use the fake
one if the model has to match the original monsters closely.

In a tileset, the shadow on the floor is part of the floor's artwork, darkened to 0.228 like any other surface.

## Directions

Monsters and heroes have eight directions, stored as groups in this order. Seen from above, each is an eighth of a
turn clockwise from the one before.

| Group | Faces | On screen |
| --- | --- | --- |
| 1 | South | Down, towards the camera |
| 2 | Southwest | Down left |
| 3 | West | Left |
| 4 | Northwest | Up left |
| 5 | North | Up, away from the camera |
| 6 | Northeast | Up right |
| 7 | East | Right |
| 8 | Southeast | Down right |

## The Blender template

The [modeling folder](https://github.com/diasurgical/d1-modding-kit/tree/master/modeling) has `template.blend`, with
the camera, the light, the colors and a shadow floor as described here. The view follows the size of the image, so you
can change the resolution without changing the scale. `render-sprite.py`, included in the template, renders
animations in all eight directions. [Rendering a Monster](rendering-a-monster.md) and
[Rendering an Item or Object](rendering-an-item.md) go through it step by step. `tileset.blend` has the same camera and
light at the scale of a megatile, see [Rendering a Tileset](rendering-a-tileset.md).

The template needs Blender 5.0 or later. The [README](https://github.com/diasurgical/d1-modding-kit/blob/master/modeling/README.md)
explains how to use it and how to convert it for older versions.

## How close it is

The numbers were checked against the cathedral. The angle of the light follows from the shadows its arches cast on
the floor, and the brightness from its plain walls. Scaled to the same brightness on top, a render compares like this:

| Surface | Game | Render |
| --- | --- | --- |
| Top of a wall | 92 | 92 |
| Right-facing wall | 73 | 75 |
| Left-facing wall | 42 | 43 |
| Shadow | 21 | 21 |

The direction of the light is within about two degrees. The monsters and heroes weren't measured.
