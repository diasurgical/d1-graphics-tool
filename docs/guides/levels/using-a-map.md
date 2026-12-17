# Using a Map

This guide gets the map of [Creating a Map](creating-a-map.md) into the game: you export it, try it out and give it a
place where players can get to it. At the end is [a list of the maps of the game](#the-maps-of-the-game) and where they
are used.

![The hero at the stairs of the finished map](../../assets/images/tiled/warp-game.png)

## Exporting the map

The game can't read a TMX, so make a DUN file from it:

1. Make a mod, as in [Editing DUN Files](editing-dun-files.md#before-you-start), and add the folder `levels/chapel` to
    it.
2. Save the map with File > Save.
3. Choose File > Export As.
4. Select the type "Diablo map format", the last one in the list.
5. Go to the folder `levels/chapel` of your mod, type `chapel.dun` as the name with its extension, and save.

![Export As in the File menu, and the file type in its dialog](../../assets/images/tiled/export-as.png)

```
mods/
  mymod/
    levels/chapel/chapel.dun
    lua/mods/mymod/init.lua
```

After a change, save the map and choose File > Export, or press Ctrl+E. It writes to the same file again without asking.

!!! warning "Export As, not Save As"
    Keep working in the TMX. With Save As, the tab becomes the DUN file itself, and from then on File > Save no longer
    updates your TMX. If Tiled says that the file extension doesn't match the chosen file type, you are in Save As and
    about to write a TMX with the wrong name. Click No.

## Trying it

In a [debug build](../debug-mode/debug-build.md) you can go straight to the map. Enable the mod, start a new game and
type in the [console](../debug-mode/debug-build.md#the-console):

```lua
dev.level.warp.map("levels\\chapel\\chapel", 1, 27, 20)
```

| Part | |
| --- | --- |
| `"levels\\chapel\\chapel"` | The path in the mod, with `\\` between the folders and without `.dun` |
| `1` | The level type: `1` cathedral, `2` catacombs, `3` caves, `4` hell, `5` hive, `6` crypt. The last two need Hellfire |
| `27, 20` | Where the hero arrives |

For the place to arrive, look at the tile in Tiled's status bar, double both numbers and add 16. The tile in front of the
stairs is `5, 2`, which gives `26, 20`. Add 1 to either number for the other subtiles of the tile. Pick a spot on the
floor, not in a wall.

- The stairs don't lead anywhere here. Go back to the town with `dev.level.warp.dungeon(0)`.
- **One map per game.** Start the game again for the next one, and after each change. A second `dev.level.warp.map`
    brings back the monsters and objects of the first map, or stops with an error.
- **Don't save while you are on the map.** That saved game can't be loaded again.

| What you see | What to do |
| --- | --- |
| "Failed to open file" | The path is wrong, or the mod isn't enabled |
| The map is made of the wrong tiles | The number of the level type doesn't match the tileset |
| The hero stands in the dark rock | The position is off. Did you double it and add 16? |
| There is floor outside the rooms | There are empty cells. Fill them with [rock](creating-a-map.md#the-rock) |

[Monsters and Objects](monsters-and-objects.md#if-something-is-wrong) and [Rooms](rooms.md#if-something-is-wrong) list
what can go wrong with those.

## Giving it a place in the game

The console is only for testing, players don't have it. A mod can't add a level to the dungeon, or stairs to one, so a
map needs a place that the game already has:

| Place | How players get there | What to know |
| --- | --- | --- |
| [An arena](#as-an-arena) | Type `/arena` in town | Any map with the cathedral or hell tileset. Only in multiplayer, which includes playing offline on your own |
| [A quest level](#as-a-quest-level) | The entrance of the quest | Also in single player. It has to fit the quest |
| [A town](../lua/creating-a-town.md#a-map-of-your-own) | A towner, or where a script sends them | Any tileset. No monsters, and doors don't open |

## As an arena

DevilutionX has three small maps for players to fight each other. They work just as well with monsters, and nothing in
the game depends on what is in them. So this is the easiest place for a map of your own.

The Church Arena uses the cathedral, like our map. The game has its stairs on tile `6, 2`, and ours are on `5, 1`, so
everything has to move by one tile:

1. Open `chapel.tmx`. Make sure that all layers are visible, hidden ones don't move.
2. Choose Map > Offset Map. Set X and Y to `1` and check Wrap for both. The rock that is pushed out on one side then
    comes back in on the other, so there are no empty cells.

    ![The Offset Map dialog](../../assets/images/tiled/offset-map.png)

3. Choose File > Save As and save it as `church.tmx`, next to `chapel.tmx`. Select the type "Tiled map files".
4. Choose File > Export As, with the type "Diablo map format", and save it in your mod as `arena/church.dun`.

Multiplayer only works with a packed mod:

1. [Pack the mod](../../getting-started/mod-setup.md#putting-the-mod-in-devilutionx) into `mymod.mpq`, and put that in
    the `mods` folder instead of the folder `mymod`.
2. Start DevilutionX and enable the mod under Settings > Mods.
3. Choose Multi Player and then Offline, and make a hero. The ones of single player aren't listed.
4. In town, press Enter, type `/arena 1` and press Enter again.

![Typing /arena 1 in town, and fighting the skeletons in the second room](../../assets/images/tiled/arena-game.png)

This works in every build of the game. The stairs take the hero back to the town, next to Farnham. To play it with
others, all players need the same mod.

| Command | File | Tileset | The hero arrives on | Exit |
| --- | --- | --- | --- | --- |
| `/arena 1` | `arena/church.dun` | Cathedral | Tile 6, 3 | Tile 6, 2 |
| `/arena 2` | `arena/hell.dun` | Hell | Tile 9, 5 | Tile 8, 5 |
| `/arena 3` | `arena/circle_of_death.dun` | Hell | Tile 7, 5 | Tile 6, 5 |

The map can have any size up to 40 × 40 tiles, as long as those two tiles are in it. The name can't be changed, the
automap keeps calling it Church Arena.

## As a quest level

Four quests have a level of their own. Their maps are read from these files:

| Level | When the hero enters | After everything is opened | Size | The hero arrives on | Exit |
| --- | --- | --- | --- | --- | --- |
| Poisoned Water Supply | `l3data/foulwatr.dun` | | 19 × 37 | Tile 7, 33 | Tile 7, 33 |
| Skeleton King's Lair | `l1data/sklkng2.dun` | `l1data/sklkng1.dun` | 37 × 25 | Tile 33, 14 | Tile 33, 13 |
| Chamber of Bone | `l2data/bonecha1.dun` | `l2data/bonecha2.dun` | 32 × 18 | Tile 27, 12 | Tile 27, 11 |
| Archbishop Lazarus' Lair | `l1data/vile2.dun` | `l1data/vile1.dun` | 21 × 23 | Tile 9, 10 | Tile 9, 8, a portal |

The files are in `levels`, in your mod as in the kit. The level keeps its tileset: caves for the Poisoned Water Supply,
catacombs for the Chamber of Bone and the cathedral for the other two.

### The Poisoned Water Supply

Choose this one for a map of your own. Nothing in it is fixed but the entrance:

- Draw it with the caves tileset. It can have another size than the original, up to 40 × 40 tiles.
- Keep the entrance where it is. The easiest way is to open `foulwatr.dun`, keep the tiles around `7, 33` and redraw the
    rest.
- The quest is done when all monsters are dead. So place at least one, and none that the hero can't reach. Without
    monsters the quest is done as soon as the hero walks in.
- A skeleton can hide in a plain barrel or a sarcophagus, and it counts too. The hero then has to open them all to
    finish the quest. Leave them out if you don't want that. Explosive barrels are always empty.

The map can also be part of the cathedral: set `qlvlt` of the quest in
[`quests/questdat.tsv`](../data/quests.md#what-you-can-change) to `DTYPE_CATHEDRAL`, and draw it with that tileset. It
then has to be 40 × 40 tiles without empty ones, as the game fills what is left with a tile of the caves. The colors
still come from `l3data/l3pfoul.pal`, and from `l3pwater.pal` once the water is clean, so both have to fit the tileset.
The tooltip "Back to Level 2" only shows on the stairs of the caves.

When the last monster dies, the game moves colors 1 to 31 of the palette two places. Walls that use those colors get
bright specks in the dark until the hero comes back. A tileset of your own can avoid that by leaving them out.

### The other three

These have rooms that open when the hero pulls a lever, breaks a crucifix or reads a book. The game has the position of
everything that belongs to this in its code. So change them, but don't replace them:

- **Keep the size** and the entrance.
- **Keep the levers, crucifixes, books and magic circles** that are on the map, each on its subtile. The game can crash
    without them.
- **Make each change in both files.** A part that opens is copied from the second file, so what you only changed in the
    first is gone when it does. The monsters and objects come from the first one.
- **Leave room for the bosses.** The Skeleton King, Lazarus, Red Vex and Black Jade aren't on the map, the game adds
    them. The Skeleton King stands on tile `9, 15`, Lazarus on `8, 15`, and the other two on `12, 14` and `11, 16`.

The [rooms](rooms.md#where-walls-can-fade) of these three are in another file.

### Trying a quest level

In a debug build, `dev.level.warp.quest(n)` takes you there: `1` is the Skeleton King's Lair, `2` the Chamber of Bone,
`4` the Poisoned Water Supply and `5` Lazarus' Lair. Otherwise, find the entrance in a new game. Turn off Settings >
Gameplay > Randomize Quests first, or the quest may not be in it.

Start a new game after each change. A game in which the hero has been on the level keeps the old monsters and objects.

## The maps of the game

Besides the arenas and the quest levels, the game uses these. All but the last two are in `levels`.

### In the town

`towndata/sector1s.dun` to `sector4s.dun` are the four parts of Tristram, see [Editing DUN
Files](editing-dun-files.md#opening-a-map).

### In the random levels

These are pieces that the game puts somewhere into a random level. It makes a spot of the right size first, so **keep the
size of the original**. Most of them have parts that open later. As on the quest levels, the opened parts come from a
second file.

| Where | At first | Opened | Monsters from | Size |
| --- | --- | --- | --- | --- |
| The Butcher's room | `l1data/rnd6.dun` | | | 6 × 6 |
| Entrance to the Skeleton King's Lair | `l1data/skngdo.dun` | | | 7 × 7 |
| Ogden's Sign | `l1data/banner2.dun` | `l1data/banner1.dun` | `banner1.dun` | 8 × 8 |
| Valor | `l2data/blood2.dun` | `l2data/blood1.dun` | `blood2.dun` | 10 × 16 |
| Entrance to the Chamber of Bone | `l2data/bonestr1.dun` | `l2data/bonestr2.dun` | | 7 × 7 |
| Halls of the Blind | `l2data/blind1.dun` | | `l2data/blind2.dun` | 11 × 11 |
| Anvil of Fury | `l3data/anvil.dun` | | `anvil.dun` | 9 × 9 |
| Warlord of Blood | `l4data/warlord2.dun` | `l4data/warlord.dun` | `warlord.dun` | 8 × 7 |
| Lazarus in multiplayer | `l4data/vile1.dun` | | `vile1.dun` | 7 × 7 |
| Diablo's level, the first part | `l4data/diab1.dun` | | `diab1.dun` | 6 × 6 |
| Diablo's level, the other parts | `l4data/diab2a.dun`, `diab3a.dun`, `diab4a.dun` | `diab2b.dun`, `diab3b.dun`, `diab4b.dun` | The `a` files | 11 × 12, 11 × 11, 9 × 9 |
| Cornerstone of the World (Hellfire) | `nlevels/l5data/cornerstone.dun` | | | 5 × 5 |
| Na-Krul's room (Hellfire) | `nlevels/l5data/uberroom.dun` | | | 4 × 6 |

The pieces without monsters in this table can't have any: what you place there doesn't show up in the game. Objects only
work in `blind2.dun`, `warlord.dun`, `diab1.dun`, `diab2a.dun` and `diab3a.dun`, and in `blood2.dun`, where they appear
once the last blood stone is in place.

### Not used

The kit also has maps that the game never reads, so changing them does nothing: `hero1`, `hero2`, `lv1mazea`,
`lv1mazeb`, `rnd1` to `rnd5`, `sklkng`, `sklkngdr` and `skngdc` in `l1data`, `blood3` in `l2data`, `lair` in `l3data`,
and `vile2` and `vile3` in `l4data`. They can be a good start for a map of your own.
