# Diablo 1 monster modeling with Blender

`template.blend` has the camera, lighting and shadow floor set up to match the game. It is saved with Blender 5.3 and opens in 5.0 and later. For older versions, open it in Blender 4.5 LTS and save it again from there.

- Place the model at the center of the scene, where the Suzanne example is. Everything is rotated around this point when rendering.
- Set the render resolution to the sprite size. The camera adjusts to it, so the scale of the model and its position above the bottom of the frame stay the same.
- Set the color space of image textures to Non-Color. The game's graphics are shaded without color management, so the template uses the Raw view transform and the light is balanced for it. Flat ground is then rendered in the same colors as its texture. Plain colors look darker than in the color picker, so pick them brighter.
- Use Eevee. Cycles also works, but bounced light makes the shading differ slightly from the game.
- The shadow floor is hidden in the viewport but shows up in the render. To render without a shadow, turn off Object > Visibility > Ray Visibility > Camera for `Eevee shadow collector`.
- Run `render-sprite.py`, also included in the template, to render the animation from all 8 directions. The instructions are at the top of the script.

After saving all animations as .cl2, update the monstdat.tsv file by adding the folder and the first part of the file name in `assetsSuffix`. Input the sprite width in the `width` column. Specify the length of each animation in the `frames[6]` column in the order of neutral, walk, attack, hit, death, special (use 0 if it doesn't exist). Set `animFrameNum` to the frame where the attack animation makes an impact, and similarly, do so for `animFrameNumSpecial` if there's a special animation.
