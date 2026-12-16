# Diablo 1 modeling with Blender

`template.blend` has the camera, lighting and shadow floor set up to match the game. It is saved with Blender 5.3 and opens in 5.0 and later. For older versions, open it in Blender 4.5 LTS and save it again from there.

- Place the model at the center of the scene, where the Suzanne example is. Everything is rotated around this point when rendering.
- Set the render resolution to the sprite size. The camera adjusts to it, so the scale of the model and its position above the bottom of the frame stay the same.
- Set the color space of image textures to Non-Color. The game's graphics are shaded without color management, so the template uses the Raw view transform and the light is balanced for it. Flat ground is then rendered in the same colors as its texture. Plain colors look darker than in the color picker, so pick them brighter.
- Use Eevee. Cycles also works, but bounced light makes the shading differ slightly from the game.
- The shadow floor is hidden in the viewport but shows up in the render. To render without a shadow, turn off Object > Visibility > Ray Visibility > Camera for `Eevee shadow collector`.
- `Safe area` shows the space that is visible from all 8 directions at the current resolution, and `Treadmill` how fast the floor passes below a walking monster. Neither is rendered.
- Give each action a manual frame range and a custom property `frames`, the number of frames it has in the game. Run `render-sprite.py`, also included in the template, to render all of them from 8 directions. The instructions are at the top of the script.

`mannequin.blend` is the template with a sample model that has all the animations of a monster. `club.blend` has an item, with its drop animation and its inventory icon in two scenes.

`tileset.blend` is a plain but complete cathedral with walls, arches, doors, grates, stairs and a lamp, with one megatile per frame of the timeline. One unit is one subtile in it. Run `render-tileset.py`, also included in the file, to render the megatiles and cut them into sheets for the tool. Its second scene, `Load screen`, is a room built from the same blocks, with its own camera and lights.

`menu.blend` has the main menu, the title screen, the logo and the symbols beside the menu entries, each in a scene of its own. The scene `Intro` is an animation with the same room and the monster. The font is [New Rocker](https://fonts.google.com/specimen/New+Rocker), under the SIL Open Font License.

[Rendering a Monster](../docs/guides/3d-rendering/rendering-a-monster.md) explains all the steps, from placing the model to adding the monster to the game. [Rendering an Item or Object](../docs/guides/3d-rendering/rendering-an-item.md) does the same for items and the objects of the dungeon, and [Rendering a Tileset](../docs/guides/3d-rendering/rendering-a-tileset.md) for the walls and floors of a level, and [Rendering a Load Screen](../docs/guides/3d-rendering/rendering-a-load-screen.md) for the picture shown while it loads. [Creating a Main Menu](../docs/guides/fonts/creating-a-menu.md) covers the menu, and [Replacing the Intro](../docs/guides/videos/replacing-the-intro.md) the video.
