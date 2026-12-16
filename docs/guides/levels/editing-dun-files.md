# Editing DUN Files

Diablo stores fixed maps such as the town and quest areas in DUN files. This guide opens one of them in
[Tiled](https://www.mapeditor.org/), changes it and shows the result in the game: the town gets a longer wall, next to
where a new game starts.

![A Diablo level opened in Tiled](../../assets/images/tiled/tiled.png)

## Before you start

[Set up the Tiled kit](../../getting-started/mod-setup.md#setting-up-the-tiled-kit). Leave "DUN files" checked when you
export the tilesets: the tool then copies the maps of the game into the kit's `levels` folder, under the same paths as
in the game, such as `levels/towndata/sector1s.dun`.

You also need a mod to put the map in. Make a folder for it in the `mods` folder of DevilutionX (see [Putting the mod
in DevilutionX](../../getting-started/mod-setup.md#putting-the-mod-in-devilutionx)), with an empty text file named
`init.lua` at this path:

```
mods/
  mymod/
    lua/mods/mymod/init.lua
```

## Opening a map

!!! warning "Open the tilesets before the map"
    - Open three tilesets first: the monsters, the objects and the one of the level. Only then open the map.
    - Have only **one** level tileset open. Close the tab of any other before you open the map.

A DUN file only holds the numbers of its tiles, monsters and objects, not which tileset they are from. The kit looks
them up in the tilesets that are open in their own tabs at the moment you open the map. Without them the map comes up
empty, and with the tileset of another level it is made of the wrong tiles.

1. Open `diablo.tiled-project` in Tiled. The Project view on the left lists the files of the kit.
2. Under `tilesets`, double-click `monsters.tsx`, `objects.tsx` and the tileset of the level. For the town that is
    `tristram_mega.tsx`. Each opens in a tab.
3. Under `levels/towndata`, double-click `sector1s.dun`.

![The first part of the town in Tiled, with the three tilesets open in tabs](../../assets/images/tiled/town-sector-open.png)

The town is made of four maps, `sector1s.dun` to `sector4s.dun`. This one is the southern part, with the well and most
of the houses.

To open a map of another level, first close the tab of `tristram_mega.tsx`, then open the tileset of that level. The
monsters and objects can stay open.

| Tileset | Level |
|---------|-------|
| `tristram_mega.tsx` | Town (`towndata`) |
| `cathedral_mega.tsx` | Cathedral (`l1data`) |
| `catacombs_mega.tsx` | Catacombs (`l2data`) |
| `caves_mega.tsx` | Caves (`l3data`) |
| `hell_mega.tsx` | Hell (`l4data`) |
| `crypt.tsx` | Crypt (Hellfire) |
| `hive.tsx` | Hive (Hellfire) |

### If something is wrong

| What you see | What to do |
|--------------|------------|
| "You must have the dungeon tileset open", or the same for the monster or object tileset | Close the map without saving, open the tileset and open the map again. Saving now would remove what couldn't be loaded |
| The map is a jumble of wrong tiles | The tileset of another level was open. Close the map without saving, and close that tileset |
| "Unknown object id" or "Unknown monster id" | The map has a number that the kit has no tile for. Click OK each time; it is left out, also when you save. `sector2s.dun` does this, and the game doesn't use the objects in the maps of the town |
| DUN files aren't in the Project view | The extension is off, see [step 4 of the setup](../../getting-started/mod-setup.md#setting-up-the-tiled-kit) |

## Making a small change

A new game starts in front of the house by the river. East of it is a short piece of stone wall, which we make longer.

1. Zoom in on the wall with Ctrl and the mouse wheel. Hold the space bar and move the mouse to move the map.
2. Select "Tile Layer 1" in the Layers view and pick the Stamp Brush (B).
3. The wall is two tiles, at 15, 8 and 15, 9. The status bar at the bottom left shows the position of the tile under
    the mouse. Hold the right mouse button on the first tile, drag to the second and release. This picks up the two
    tiles, and the brush now draws them.
4. Move the mouse one tile toward the house, until the status bar shows 15, 10, and click. The new tiles replace the
    end of the old wall and the grass next to it.

    ![Picking up the wall, moving it one tile and the longer wall](../../assets/images/tiled/extend-wall.png)

5. Save with File > Save. The map was opened from a DUN file, so it is saved as one.

Ctrl+Z takes back a change. To get the original map back later, delete the DUN file from the `levels` folder and export
the tilesets again. An export never overwrites a DUN file that is already there, so your changes are safe.

## Seeing it in the game

1. Copy the map from the kit to your mod, under the same path:

    ```
    mods/
      mymod/
        levels/towndata/sector1s.dun
        lua/mods/mymod/init.lua
    ```

2. Start DevilutionX and enable the mod under Settings > Mods.
3. Start a new game. The wall now reaches almost to the house:

    ![The longer wall next to the hero at the start of a new game](../../assets/images/tiled/town-wall-game.png)

You can't walk through the new wall either: whether a tile blocks the way is part of the tileset, so it comes along
with the tile.

Each time you change the map, save it and copy it again. If the old map still shows, check that the path in the mod is
the same as in the `levels` folder of the kit.

## Next

- [Creating a Map](creating-a-map.md) makes a map from scratch.
- [Stamps](stamps.md) are ready-made walls, stairs and rooms, for new maps and the ones of the game.
- [Monsters and Objects](monsters-and-objects.md) places, moves and removes them.
- [Rooms](rooms.md) decide which walls fade when they hide the hero.
- [Using a Map](using-a-map.md) gets a map of your own into the game, and lists the maps the game has.
