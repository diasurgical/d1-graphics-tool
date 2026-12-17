# Diablo Modding Kit

Move Griswold to the well, give him a new line of dialog, or build a whole town. The Diablo Modding Kit brings
together the tools, examples and step-by-step guides for making Diablo and Hellfire mods for
[DevilutionX](https://github.com/diasurgical/DevilutionX).

## Make your first mod

1. [Set up a mod folder](getting-started/mod-setup.md#putting-the-mod-in-devilutionx) so you can try your changes
    in the game without touching the original files.
2. Start small. [Show a welcome message](guides/lua/first-steps.md#hello-tristram) with a few lines of Lua, or
    [move Griswold](guides/npcs/moving-a-towner.md#moving-him-in-tristram) by changing two numbers in a data table.
3. Enable your mod in **Settings > Mods** and start a game to see the result.

The guides and demo mod target the development version of DevilutionX (1.6). Before planning a bigger project,
check [what a mod can and can't change](getting-started/what-a-mod-can-change.md).

## Diablo 1 Graphics Tool

[Install Diablo 1 Graphics Tool (D1GT)](getting-started/installation.md) for most projects involving graphics or maps.
[Open the game's archives](getting-started/opening-mpq.md) to find a sprite, preview its animations and colors in
[the main window](getting-started/main-window.md), then [export it](getting-started/exporting.md) to your image
editor. D1GT also prepares tilesets for Tiled and packs your finished mod into an MPQ.

## Choose a project

- **Build a dungeon.** [Set up Tiled](getting-started/mod-setup.md#setting-up-the-tiled-kit),
    [draw a map](guides/levels/creating-a-map.md) and [play it in the game](guides/levels/using-a-map.md).
- **Make a monster.** [Render a model in Blender](guides/3d-rendering/rendering-a-monster.md),
    [turn the frames into a sprite](guides/sprites/creating-a-sprite.md) and
    [give the monster its stats](guides/data/monsters.md).
- **Give a towner a job.** [Add a dialog option](guides/lua/towner-dialog-option.md) and
    [create a task for the player](guides/lua/creating-a-task.md).
- **Change the title screen.** [Create a main menu](guides/fonts/creating-a-menu.md) and
    [replace the music](guides/sound/music.md).

## Play the Crash-Test Cathedral

![A hero surrounded by training dummies in the cathedral](assets/images/demo-mod/dummies.png)

Training dummies have taken over the cathedral. [Play the demo mod](guides/the-demo-mod.md), then follow the
links from each part of the mod to the files and guides that show how it was made.

## Help and versions

Ask on the [Diasurgical Discord](https://discord.gg/devilutionx) or [contribute a guide](development/contributing.md#contributing-a-guide).
You can read the docs for the [latest release](https://diasurgical.github.io/d1-modding-kit/latest/) or the
[development version](https://diasurgical.github.io/d1-modding-kit/prerelease/) of the kit.
