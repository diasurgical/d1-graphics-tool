# Creating a Main Menu

The menu is the first thing a player sees of your mod. This guide replaces its background, the logo, the symbols beside
the selected entry, the font and the title screen. The entries and their positions are part of the game and stay the
same.

You need a paint program such as GIMP. The images can come from anywhere. The sample is rendered from `menu.blend` in
the [modeling folder](https://github.com/diasurgical/d1-modding-kit/tree/master/modeling), which needs Blender 5.0 or
later.

![The menu of the sample in a window of 1600 by 600](../../assets/images/menu/menu-in-game.png)

## The files

All of them go into the `ui_art` folder of your mod:

| File | What it is | Size in pixels |
| --- | --- | --- |
| `mainmenu.pcx` | Background of the main menu | 640×480 |
| `mainmenuw.clx` | The same for wide screens | 1366×480 |
| `smlogo.pcx` | Logo, on nearly every menu screen | 15 frames of 390×154 |
| `focus42.pcx` | Symbols beside the selected entry, in the main menu | 8 frames of 42×42 |
| `focus.pcx`, `focus16.pcx` | The same for smaller entries | 8 frames of 30×30 and 20×20 |
| `title.pcx` | Background of the title screen | 640×480 |
| `logo.pcx` | Logo of the title screen | 15 frames of 550×216 |

The frames of an animation are stacked from top to bottom in one image. The number of frames is fixed,
and each one shows for 60 ms.

DevilutionX comes with its own `mainmenuw.clx`, so always make both backgrounds. Otherwise the sides of the old picture
show next to yours.

The other screens have backgrounds of their own, such as `selhero.pcx` for choosing a hero, `selgame.pcx` for the
difficulty and `credits.pcx`. They work in the same way as the main menu.

!!! note "Hellfire"
    Hellfire uses other files for the logos: `hf_logo2.pcx` in the menu and `hf_logo1.pcx` on the title screen, both
    with 16 frames, and `hf_titlew.clx` behind the latter. Don't add these to a mod for Diablo, as the game then uses
    them there too.

## The palette

The game takes the palette of a menu screen from its background. Everything on top is drawn with it too: the logo,
the symbols and the text. So the background can't use all 256 colors for itself:

![The palette of the sample menu, with the part for the picture marked](../../assets/images/menu/palette.png)

- **32–111** are free. That is five full rows, or 80 colors.
- **112–239** are the same on every menu screen. Your picture can use these colors, but not change them.
- **Keep the rest as it is.** Other graphics use some of these colors, and 250 is the transparent one.

The logo and the symbols show up on several screens, so make them from 112–239 only.

## The background

Leave the top 154 pixels to the logo. The entries are in the middle below it, so keep that area dark and without much
contrast. The symbols are at the left and right of the middle 640 pixels.

On screens larger than the picture, the game fills the rest with black, so let the edges [fade
out](../3d-rendering/rendering-a-load-screen.md#fading-out-the-edges). Paint or render the wide picture first. The
smaller one is cut from its middle.

### Making the palette

1. Open the wide picture in GIMP. Choose Image > Mode > Indexed, with a maximum of 80 colors, and export it as
    `colors.pcx`. Then undo the change of the mode.
2. Open `colors.pcx` in the tool and choose Color > Export Palette as Image. Save it as `colors.png`. It has one pixel
    per color, and those of your picture are in the first five rows.
3. Open `ui_art/title.pcx` with [File > Open from MPQ](../../getting-started/opening-mpq.md) and export its palette as
    `menu-palette.png`.
4. In GIMP, copy the first five rows of `colors.png`, 16×5 pixels. Paste them into `menu-palette.png` below its second
    row, and export it again.
5. Back in the tool, with `title.pcx` still open, choose Color > Import Palette from Image and select
    `menu-palette.png`. Save it with Color > Save Palette As as `menu.pal`.

### Making the files

1. Open `menu-palette.png` in GIMP. In Windows > Dockable Dialogs > Palettes, right-click the list, choose Import
    Palette and select the image.
2. Go back to the wide picture. Choose Image > Mode > Indexed again, this time with Use Custom Palette, the new palette
    and Floyd-Steinberg dithering. Export it as `wide.png`.
3. Choose Image > Canvas Size, set it to 640 by 480, press Center and set Resize Layers to All Layers. Export it as
    `menu.png`.
4. In the tool, choose File > Import > Sprite Sheet. Select `menu.png`, set Frames to 1 and select `menu.pal` as the
    palette. Save it as `ui_art/mainmenu.pcx` in your mod folder.
5. Do the same with `wide.png`, and save it as `ui_art/mainmenuw.clx`.

## The logo

Make 15 images of 390×154 with a transparent background, named `logo-0001.png` and so on, in a folder of their own.
The animation starts over after the last one, so it has to lead back to the first. In the sample only the light
flickers.

- **Give the letters a dark outline.** They are then easy to read on a light background too.
- **Don't rely on soft edges.** A pixel is either visible or not.
- **Stay close to the shared colors.** There is a yellow, but no warm yellow between it and the orange. The sample is
    lit with nearly white light for this reason.

To keep the logo to a few clean colors, give the tool a palette with only those:

1. Copy `menu-palette.png` to `logo-palette.png`. In GIMP, paint every pixel that the logo shouldn't use in pure green
    (0, 255, 0), the transparent color. The sample keeps 128–135 (yellow), 176–191 (gold) and 232–239 (gray).
2. Turn the folder into a sprite on the [command line](../../reference/command-line.md):

    ```sh
    D1GraphicsTool convert -p logo-palette.png logo/ smlogo.clx
    ```

3. Open `smlogo.clx` in the tool. Choose Color > Import Palette from Image, select `logo-palette.png` and click Import
    All Colors.

    ![The logo of the sample with its palette](../../assets/images/menu/logo.png#only-light)
    ![The logo of the sample with its palette](../../assets/images/menu/logo-dark.png#only-dark)

4. Click Play to check the animation, then save it as `ui_art/smlogo.pcx`. The tool puts the frames below each other
    and fills the background with color 250.

## The symbols

The original pentagrams make half a turn in 8 frames. The sample does the same with a crash test marker. It has the
same pattern on both sides, so the last frame leads back to the first.

Make them like the logo, with the same palette, in all three sizes: `focus42.pcx`, `focus.pcx` (30×30) and
`focus16.pcx` (20×20). When saving these, the tool also writes a `.bin` file. The game doesn't need it, so you can delete
it.

## The font

[Importing a Font](importing-a-font.md) explains how to replace the font. The menus use sizes 24, 30 and 42, and
some titles in the game use 46. The sample has [Germania One](https://fonts.google.com/specimen/Germania+One) in these
four sizes.

The importer doesn't smooth the letters, so choose a font with clear, thick lines. Check size 24 first, as it's the
hardest to read. Size 12 is even smaller, so the sample keeps the original there.

!!! note
    The game uses these fonts outside of the menu as well, for example in stores and for the pause menu.

## The title screen

![The title screen of the sample](../../assets/images/menu/title-in-game.png)

The title screen shows before the menu. Make `title.pcx` like the background of the menu, with a palette of its own.
There is no wide version for Diablo, so it has to fade to black within its 640×480 pixels.

The logo covers the area from 182 to 398 pixels below the top, so put the subject above it. The copyright notice is
below the logo, and the game draws it itself.

`logo.pcx` is the same logo in 550×216. Render it again at that size instead of scaling the small one up.

## The sample in Blender

`menu.blend` has a scene for each image. Select one in the scene list at the top right of the window:

| Scene | What's in it |
| --- | --- |
| `Main menu` | A room made of the blocks of the [tileset](../3d-rendering/rendering-a-tileset.md), with three copies of the [monster](../3d-rendering/rendering-a-monster.md) |
| `Title screen` | The same room and lights with a camera close to the monster, and a red light from below |
| `Logo` | Text objects with a camera from the front. One unit is 100 pixels |
| `Selector` | A disc that turns by 180° |

[Rendering a Load Screen](../3d-rendering/rendering-a-load-screen.md) explains how to build and light such a room. To
make your own logo, select a text object, press Tab and type. The black copies behind it are the outline and share one
text of their own, so change that too. The font is [New Rocker](https://fonts.google.com/specimen/New+Rocker).

The command line renders them all:

```sh
blender -b menu.blend -S "Main menu" -o /path/to/output/menu- -f 1
blender -b menu.blend -S "Title screen" -o /path/to/output/title- -f 1
blender -b menu.blend -S Logo -o /path/to/output/logo/logo- -a
blender -b menu.blend -S Selector -o /path/to/output/focus42/focus- -a
```

For the larger logo and the smaller symbols, change the resolution in the Output properties and render again.

## Trying it

Enable the mod, restart the game and look at the main menu in a window of 640 by 480 and in a wide one. Then open Single Player and
Settings to see the logo, the symbols and the font on other screens.

If the title screen doesn't show, set Splash in the settings to Title Screen and restart the game.
