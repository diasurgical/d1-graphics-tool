# Rendering a Monster

This guide turns an animated 3D model into the sprites of a monster: placing it in the Blender template, fitting its
animations to the game, rendering them from all eight directions and making the CL2 files.

You need Blender 5.0 or later and, from the
[modeling folder](https://github.com/diasurgical/d1-modding-kit/tree/master/modeling), one of these:

- `template.blend`, for a model of your own. It has the [camera and light](camera-and-light.md) of the game.
- `mannequin.blend`, the same with a wooden mannequin that has all its animations. Use it to try the steps below, or
    to see how something is set up. You can also use it as the base of your own monster.

![Six mannequins around the hero in the cathedral](../../assets/images/3d-rendering/monster-in-game.png)

## Placing the model

1. Open the template, delete Suzanne and add your model with File > Append or File > Import.
2. Put the point it stands on at the center of the scene, with the feet on the floor (Z = 0). The camera turns around
    this point.
3. Turn it to face the same way as Suzanne did, towards -Y (the front view, Numpad 1).
4. Scale it to its real size. One unit is one meter, so a person is about 1.8 units tall.
5. In the Output properties, set the resolution to the size of the sprite. The game's monsters are 96, 128 or 160
    pixels wide. The scale stays the same, a larger sprite only has more room. Use the same size for all animations.
6. Set the color space of the textures to Non-Color. See [Colors](camera-and-light.md#colors) for why.

The sprite gets the [shared colors](../palettes/the-palette.md#the-built-in-palette) of the game, which come in ramps from
light to dark. A material that lies between two ramps gets blotches of both, so pick colors that are close to one. The
wood of the mannequin follows the beige ramp.

Press Numpad 0 to see the model as the camera does.

## Staying inside the image

What leaves the image is cut off. A pose that fits in one direction may not fit in another, so the template has a
**Safe area**: the space that all eight directions show. It follows the resolution you set, and isn't rendered.

![The mannequin standing and lying in the safe area of a 128×128 sprite, seen from the side](../../assets/images/3d-rendering/safe-area.png)

The camera looks down at an angle, which gives the shape its slanted bottom and pointed top:

| Limit | 128×128 | 160×160 |
| --- | --- | --- |
| Distance from the center, on the floor | 0.66 m | 0.66 m |
| Distance from the center, at the widest | 1.62 m | 2.03 m |
| The widest part starts at a height of | 0.56 m | 0.79 m |
| and ends at | 2.43 m | 3.14 m |
| Height in the center | 3.37 m | 4.31 m |

The limit on the floor is the one to plan for. It comes from the 13 pixels below the feet, so a larger sprite doesn't
change it. It decides how large the base of a monster can be, and how it can die:

- A person who falls flat from where they stood has their head 1.8 meters from the center, far outside. Let the body
    fall around the center instead, so that it ends up with its middle there.
- Even then, a straight body is a little too long. Bend the legs or curl it up, as the mannequin does.
- Arms and weapons count too. Let them land close to the body.

The shadow isn't part of the safe area. It falls up and to the left in the image, by about a third of the height of
whatever casts it. A wide monster that just fits can lose the edge of its shadow, which is hardly noticed.

## Setting up the animations

Make each animation an [action](https://docs.blender.org/manual/en/latest/animation/actions.html) of its own. The
render script reads the length of each one from the action, so you set it once and it's saved with the file.

1. In the Action Editor, select the action and open the sidebar (N).
2. Turn on **Manual Frame Range** and set the first and last frame of the part you want.
3. For standing and walking, turn on **Cyclic Animation**. The last frame of the range has to be the same pose as the
    first. The script leaves it out, so it isn't shown twice.
4. Under Custom Properties, add a property. Click the gear next to it, name it `frames` and make it an integer. Set it
    to the number of frames the animation has in the game.
5. Turn on the shield next to the name (Fake User), or Blender drops the actions that aren't in use when you save.

![The walk of the mannequin in the Action Editor, with its range and the frames property in the sidebar](../../assets/images/3d-rendering/action-settings.png)

The number of `frames` doesn't have to match the range. The script spreads them evenly over it, so you can render an
animation from another game or a motion capture of 44 frames as 8 without changing its keys. Leave Time Stretching in
the Output properties at 100.

These are the actions of the mannequin:

| Action | `frames` | Ticks per frame | Range | Cyclic |
| --- | --- | --- | --- | --- |
| `stand` | 12 | 3 | 0–36 | Yes |
| `walk` | 8 | 1 | 0–8 | Yes |
| `attack` | 14 | 1 | 0–13 | |
| `hit` | 7 | 1 | 0–6 | |
| `death` | 16 | 1 | 0–15 | |

### Timing

The game runs at 20 ticks per second, and so does the template. If the range is as long as `frames` times the ticks
per frame, as above, the animation plays in Blender at the speed it has in the game.

- **Standing** is often slowed down to 2 to 4 ticks per frame, the other animations show a new frame every tick.
- **Attack** hits on one frame, 7 or 8 for most monsters. Remember which one, you need it later. The frames before it
    are the warning the player gets.
- **Death** ends with the corpse, which stays on the floor.

Every animation stays in place. The game moves the monster, so it must not move away from the center by itself.

## Walking

A walk always takes the monster exactly one tile further, however many frames it has. So the number of frames sets the
speed: with 8, like most monsters, it takes 0.4 seconds for a tile, and the zombie shuffles along with 24. The game
doesn't support more than 24.

The feet have to cover that same tile, or they slide over the floor. The **Treadmill** in the template shows how fast
the floor passes below the monster:

1. Select the Treadmill and find its Custom Properties in the Object properties.
2. Set **walk length** to the length of the range of your walk, 8 for the mannequin.
3. Play the animation. A foot that is on the floor has to move along with the lines.

![The 8 frames of the walk from the side, the foot on the floor stays on the same line](../../assets/images/3d-rendering/treadmill.png)

If the feet are too slow, take longer steps. If they are too fast, take shorter ones, or use fewer frames. The
mannequin takes two steps per tile. A small monster can take four.

The distance depends on the direction: 1.15 meters across the side of a tile (southwest, northwest, northeast and
southeast) and 1.62 across its corner (the other four). All directions share the animation, so the treadmill
uses the middle, 1.39. The feet are then off by about one pixel per frame. You can change it with **tile**.

Walks made for other programs often move forward. To keep the monster in place, delete the keys that move its root or
hips forward, usually the Y Location. Keep the ones that move it up and down and to the sides.

## Rendering

1. Set the output path in the Output properties to an empty folder.
2. Select one of the actions with `frames` in the Action Editor, so the script knows which object they belong to.
3. Open the Scripting workspace and press Run Script (the play button) on `render.py`.

Blender doesn't respond until it's done. The mannequin has 456 images, which takes a minute or so. You can also run it
without opening Blender, and see the progress:

```sh
blender -b mannequin.blend -o /path/to/output/ -P render-sprite.py
```

You get a folder for each action, with the images numbered by direction and frame:

```
output/
  walk/
    a1-01.png    direction 1 (towards the camera), frame 1
    a1-02.png
    ...
    a8-08.png    direction 8, frame 8
```

To render only some of the animations again, enter their names at the top of the script: `only = ['walk']`.

Look through the images for parts that are cut off at the edge, above all in the attack and the death.

## Making the sprites

Make a CL2 file from each folder, named after the monster and the
[letter of the animation](../sprites/creating-a-sprite.md#the-animations-of-a-monster). In the tool:

1. Choose File > New > Sprite.
2. Choose Edit > Frame > Append and select all images of the folder.
3. Choose Sprite > Regroup Frames and enter 8.
4. Click Play and go through the groups to check it.
5. Save it with File > Save As, for example as `mymod/monsters/mannequin/mannequinw.cl2`.

Or all at once on the [command line](../../reference/command-line.md):

```sh
D1GraphicsTool convert --groups 8 output/stand/ mymod/monsters/mannequin/mannequinn.cl2
D1GraphicsTool convert --groups 8 output/walk/ mymod/monsters/mannequin/mannequinw.cl2
D1GraphicsTool convert --groups 8 output/attack/ mymod/monsters/mannequin/mannequina.cl2
D1GraphicsTool convert --groups 8 output/hit/ mymod/monsters/mannequin/mannequinh.cl2
D1GraphicsTool convert --groups 8 output/death/ mymod/monsters/mannequin/mannequind.cl2
```

This is the attack in direction 8, in the colors of the game and at its speed:

![The mannequin swinging its club, as an animated sprite](../../assets/images/3d-rendering/attack.gif)

## Putting it in the game

Tell the game about the sprites in [`monstdat.tsv`](../sprites/creating-a-sprite.md#monsters). For the mannequin, the
columns are:

| Column | Value |
| --- | --- |
| `assetsSuffix` | `mannequin\mannequin` |
| `soundSuffix` | `zombie\zombie`, to borrow the sounds of the zombie until it has [its own](../sound/monster-sounds.md) |
| `trnFile` | Empty |
| `width` | `128` |
| `hasSpecial` | `false` |
| `frames[6]` | `12,8,14,7,16,0` |
| `rate[6]` | `3,1,1,1,1,1` |
| `ai` | `SkeletonMelee`, to fight like a skeleton instead of shuffling along like a zombie |
| `animFrameNum` | `8` |

`frames[6]` has the `frames` of your actions, in the order standing, walking, attack, hit, death and special. Then
[try it in the game](../sprites/creating-a-sprite.md#trying-it).
