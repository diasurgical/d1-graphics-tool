# Replacing the Intro

The game shows short videos, such as the intro and the ending. This guide makes a new intro in Blender, adds
sound, converts it and puts it in the game. The other videos are replaced in the same way.

The video can come from anywhere. If you already have one, go straight to [Converting it](#converting-it). The sample
is the scene `Intro` of `menu.blend` in the
[modeling folder](https://github.com/diasurgical/d1-modding-kit/tree/master/modeling), which needs Blender 5.0 or
later. You also need [FFmpeg](https://ffmpeg.org/) to convert videos, but not for rendered frames with a WAV file.

![Four moments of the sample: the arch, the walk, the close-up and the logo](../../assets/images/videos/intro.png)

[Watch the sample with sound](../../assets/videos/intro.mp4) (13 seconds)

## The videos of the game

They are all in the `gendata` folder. To replace one, save yours under its name in your
[mod](../../getting-started/mod-setup.md#putting-the-mod-in-devilutionx):

| File | When it plays | Length |
| --- | --- | --- |
| `logo.smk` | At every start, before the intro | 0:16 |
| `diablo1.smk` | The intro: at the first start, and after 30 seconds in the main menu without any input | 1:47 |
| `fprst3.smk` | When the player meets Lazarus, only in single player | 0:16 |
| `diabvic1.smk` | Diablo is dead, for the Sorcerer and the Monk | 1:15 |
| `diabvic2.smk` | The same for the Warrior and the Barbarian | 1:15 |
| `diabvic3.smk` | The same for the Rogue and the Bard | 1:15 |
| `diabend.smk` | Right after that, for everyone | 0:55 |
| `loopdend.smk` | The end. It repeats until the player presses a key | 0:05 |

Yours can have any length. The player can skip the logo, the intro and `loopdend.smk` with any key or mouse button,
and the others with Escape.

- **`loopdend.smk` must have no sound.** The game plays music during it, and a video with sound stops that music.
    Convert it with `--no-sound`, and make the last frame lead back to the first.
- **`fbutch3.smk` and `doom.smk`** are in the game's files as well, but never play.

!!! note "Hellfire"
    Hellfire has its own `logo.smk` and plays `hellfire.smk` as the intro. The other videos are the same.

## Planning it

Keep it short. The sample has three shots in 13 seconds: the [monster](../3d-rendering/rendering-a-monster.md) walks
through the arch, it swings its club at the viewer, and the logo appears on the blow.

- **Size.** The sample is 640×360. The game scales the video to the window and fills the rest with black. The original
    videos are only 320 pixels wide.
- **Frame rate.** 15 frames per second, like the originals. Fewer frames also mean less to render.
- **Colors.** Each shot gets its own palette of up to 255 colors. Dark pictures with few different colors, like the
    ones of the sample, look best.

## Animating it in Blender

Open `menu.blend` and select `Intro` in the scene list at the top right of the window. It uses the same room as the
main menu. Press Space to play it.

In a scene of your own, set the resolution, the frame rate and the last frame in the Output properties first. The
sample ends at frame 195, which is 13 seconds.

### The monster

The monster already has its animations, so they only need to be put in order:

1. Choose File > Append, open `mannequin.blend` and select the objects `Mannequin` and `Mannequin rig`. Append the
    actions `walk`, `stand` and `attack` too.
2. Select the rig and open the Nonlinear Animation editor. The rig already has an active action, the orange row. Unlink
    it in the Action Editor, as it would override the others.
3. Go to the frame where an action should start and add it with Add > Action. Put them after each other on one track.
4. In the sidebar (N), set how the action plays. A Scale of 3 makes the walk three times as long, which looks slow and
    heavy, and a Repeat of 4 plays it four times.
5. The walk stays in place, as the game moves the monster. Add an empty, make it the parent of the rig and animate its
    position. One round of the walk is 1.387 units. Set the keyframes to linear with Key > Interpolation Mode, or the
    feet slide.

### The cameras

Each shot has its own camera. To switch between them, go to the first frame of the shot in the timeline, select the
camera and choose Marker > Bind Camera to Markers.

The first two cameras move slowly towards the monster. A little movement is enough.

### The light

- **Flickering fire.** Add a keyframe to the Power of the light. In the Graph Editor, add a Noise modifier to it in the
    sidebar, with a Scale of 4 and a Strength of up to half the power.
- **Fading in and out.** Animate the Exposure in Render properties > Color Management. The sample goes from -6, which is
    nearly black, to 0.

### The logo

The logo is the one of the [menu](../fonts/creating-a-menu.md#the-logo), far away from the room so that they don't
light each other. Add > Collection Instance places it without making a copy, so changes to the logo show up in both
scenes.

### Rendering

Render images instead of a video. If something goes wrong you only have to render the missing ones, and nothing is
compressed twice:

```sh
blender -b menu.blend -S Intro -o /path/to/frames/intro- -a
```

## The sound

Mix the sound in any audio program and save it as a WAV file as long as the video. 22050 Hz is enough.

To find the time of a frame, subtract 1 and divide it by 15. In the sample, the blow is on frame 136, so its sound
starts at 9 seconds. The steps are 12 frames apart, or 0.8 seconds.

The video follows the sound volume in the settings, not the music volume.

## Converting it

The [command line](../../reference/command-line.md#videos) turns the frames and the sound into a Smacker video:

```sh
D1GraphicsTool video --fps 15 --quality 50 --sound intro.wav frames/ mymod/gendata/diablo1.smk
```

A finished video already has its sound:

```sh
D1GraphicsTool video intro.mp4 mymod/gendata/diablo1.smk
```

The sample takes 2.4 MB with a quality of 50, and 6.3 MB with the default of 75. The difference is hard to see in motion.

## Trying it

The game only plays the intro by itself the first time. Enable the mod, set Intro to ON under Start Up in the settings,
and restart the game. You can also wait in the main menu for 30 seconds.

![The intro of the sample in a window of 640 by 480](../../assets/images/videos/intro-in-game.png)

`logo.smk` still plays before it. If you don't want to replace it, the player can turn it off by setting Splash to Title
Screen.

To see the ending, you have to beat the game. Save your video as `diablo1.smk` first to check how it looks and sounds.
