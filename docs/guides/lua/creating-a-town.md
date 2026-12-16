# Creating a Town

A mod can add towns next to Tristram, each with its own map, tileset, palette and towners, and let the player travel
between them. A town is made with `towns.register` from a script (see [First Steps with Lua](first-steps.md)).

This guide makes the Market: a second Tristram, where the merchants have set up their stalls around the well. It
reuses the art of Tristram, so it needs nothing but a script. Then it shows what to change for a town with a map of
its own.

## The Market

Put this in `lua/mods/mymod/init.lua`:

```lua
local towns = require("devilutionx.towns")
local towners = require("devilutionx.towners")
local log = require("devilutionx.log")

local MARKET = 1

local id = towns.register({
  townId = MARKET,
  name = "The Market",
  -- the map: Tristram's four quarters, as the game puts them together
  sectors = {
    { path = "levels\\towndata\\sector1s.dun", x = 46, y = 46 },
    { path = "levels\\towndata\\sector2s.dun", x = 46, y = 0 },
    { path = "levels\\towndata\\sector3s.dun", x = 0, y = 46 },
    { path = "levels\\towndata\\sector4s.dun", x = 0, y = 0 },
  },
  -- where the player appears
  entries = {
    { type = "main", x = 60, y = 65 },        -- a new or loaded game
    { type = "townswitch", x = 60, y = 65 },  -- arriving from another town
    { type = "prev", x = 25, y = 31 },        -- coming up the stairs from level 1
  },
  -- the way down
  triggers = {
    { x = 25, y = 29, kind = "nextlevel", name = "the Old Cathedral" },
  },
  -- the merchants, around the well
  npcs = {
    { role = "smith", x = 63, y = 66 },
    { role = "witch", x = 64, y = 69 },
    { role = "boy", x = 63, y = 71 },
    { role = "tavern", x = 61, y = 73 },
    { role = "barmaid", x = 58, y = 73 },
    { role = "storyteller", x = 57, y = 70 },
    { role = "healer", x = 56, y = 67 },
    { role = "drunk", x = 55, y = 62, name = "Farnham the Merchant",
      gossip = { "TEXT_FARNHAM2", "TEXT_FARNHAM3" } },
  },
})

if id == nil then
  log.error("The Market could not be registered")
end

-- Ogden takes you there and back
towners.addDialogOption("ogden",
  function()
    if towns.current() == MARKET then
      return "Back to Tristram"
    end
    return "Go to the Market"
  end,
  function()
    if towns.current() == MARKET then
      towns.travel(0)
    else
      towns.travel(MARKET)
    end
  end
)
```

Start a game and talk to Ogden: "Go to the Market" takes you there, past a loading screen.

![Ogden's menu in Tristram with "Go to the Market"](../../assets/images/lua/ogden-market.png)

You arrive at the `townswitch` entry. Every merchant stands by the well, where `npcs` puts them, and Farnham has a
new name:

![The Market: each towner labeled with its place from npcs, and "Farnham the Merchant" in the info box](../../assets/images/lua/market.png)

In the Market, Ogden's menu has "Back to Tristram" instead:

![Ogden's menu in the Market with "Back to Tristram"](../../assets/images/lua/ogden-back.png)

## The town's settings

**`townId`** is the number of the town, from 1 to 255; 0 is Tristram. A saved game remembers the number of the town
the player is in, so keep it the same between versions of your mod, and pick one that other mods are unlikely to
use. A game saved in a town that no enabled mod registers loads in Tristram. Registering
a number again replaces the town. `towns.register` returns the number, or `nil` if it is missing or out of range.

**`name`** is the name of the town.

**`sectors`** are the DUN files the map is made of, each at its place on the map. `x` and `y` are in the small tiles
of [Moving a Towner](../npcs/moving-a-towner.md#coordinates), so a DUN file that is 23 tiles wide covers 46 of them.
The map is 112 by 112. A town needs at least one sector. Parts of the map that no sector covers are filled with
subtile 427 of the tileset, plain ground in Tristram's.

**`bounds`** limit how far the camera and the player go, from `min` to `max`. Without them it's the area of Tristram,
from 10 to 84:

```lua
bounds = { min = { x = 10, y = 10 }, max = { x = 84, y = 84 } },
```

**`entries`** are where the player appears, one per way of arriving:

| `type` | When |
| --- | --- |
| `main` | A new game starts, or a saved game is loaded, in this town |
| `townswitch` | The player travels here from another town with `towns.travel` |
| `prev` | The player comes up the stairs from dungeon level 1 |
| `twarpup` | The player comes up a town entrance from the dungeon. `warpFrom` is the level it leads to: 5 for the catacombs, 9 the caves, 13 hell, 17 the nest, 21 the crypt |

A way of arriving that has no entry puts the player at x 75, y 68, which is in Tristram's town square.

**`triggers`** are the ways into the dungeon: the tiles the player clicks to go down. Without any, the town has no
way down.

- `kind = "nextlevel"` leads to level 1, like the stairs of the cathedral.
- `kind = "townwarp"` leads to a deeper level, like Tristram's entrances to the catacombs, caves and hell. `level` is
    the level it leads to and `warp` the kind of level (`"catacombs"`, `"caves"`, `"hell"`, `"nest"` or `"crypt"`).
    It only works once the player has opened that entrance, as in Tristram:

    ```lua
    { x = 49, y = 21, kind = "townwarp", level = 5, warp = "catacombs" },
    ```

- `name` changes what the game says over the tile: "Down to the Old Cathedral". Without it, the game says what it says
    in Tristram.

Each trigger needs an entry to come back to: the stairs a `prev` entry, an entrance a `twarpup` entry with its level.

**`portals`** are up to four tiles where the town portals of the players open, one for each player. Without them, it's
Tristram's, in front of the cathedral:

```lua
portals = { { x = 57, y = 40 }, { x = 59, y = 40 }, { x = 61, y = 40 }, { x = 63, y = 40 } },
```

**`npcs`** are the towners, placed by role. Without `npcs`, the town has Tristram's towners at their places in
`towners.tsv`; with it, only the ones listed. Each has:

| Field | |
| --- | --- |
| `role` | The towner's role, which decides what happens when you talk to it: `smith`, `healer`, `tavern`, `storyteller`, `drunk`, `witch`, `barmaid`, `boy`, `deadguy`, `cow`, `farmer`, `cowfarmer` or `girl` (see [How Towners Work](../npcs/how-towners-work.md#the-towners)) |
| `x`, `y` | The tile it stands on |
| `name` | Another name. It is also used in menus, as in "Talk to Farnham the Merchant" |
| `anim` | Another sprite, as the path of a CEL without `.cel`, e.g. `"towners\\market\\trader"` |
| `frames`, `delay` | The number of frames of the sprite and the ticks per frame, see [How Towners Work](../npcs/how-towners-work.md#the-data-file) |
| `gossip` | The speeches it gossips with, by their ids in `txtdata/text/textdat.tsv` |

What you leave out is taken from the role's row in `towners.tsv`. A towner with another sprite plays its frames from
first to last: the role's [animation order](../npcs/animation-order.md) belongs to the original sprite.

**Travel**: `towns.travel(id)` takes the player to a town, `towns.current()` tells which town the player is in, and
`towns.exists(id)` whether a town is registered. In multiplayer, `towns.travel` takes every player of the game to the
town, so offer it in town, from a towner, as above. Every player needs the mod, packed into an MPQ (see [Save Games
and Multiplayer](../../getting-started/mod-setup.md#save-games-and-multiplayer)).

## A map of your own

To give the town its own look, make its parts and point the town at them:

1. **The tileset.** Make one as in [Creating a Tileset](../tilesets/creating-a-tileset.md), with its CEL, MIN, TIL
    and SOL, and a palette (see [The Palette](../palettes/the-palette.md)). A tileset of a dungeon level type works
    too.
2. **The map.** Make a DUN file in Tiled with your tileset (see [Editing DUN Files](../levels/editing-dun-files.md)).
    One sector can hold the whole town. Its tiles cover twice as many small tiles, which must fit in the 112 × 112
    map from its `x` and `y`: a sector at 16, 16 can be up to 48 by 48 tiles.
3. **The script.** Add `assets` with the paths of your files, and replace the sectors:

    ```lua
    assets = {
      dungeonCel = "levels\\mytown\\mytown.cel",
      min = "levels\\mytown\\mytown.min",
      megaTile = "levels\\mytown\\mytown.til",
      sol = "levels\\mytown\\mytown.sol",
      specialCels = "levels\\mytown\\mytowns",
      palette = "levels\\mytown\\mytown.pal",
      microTileLen = 16,
      loadingScreen = "levels\\mytown\\mytownload",
    },
    sectors = {
      { path = "levels\\mytown\\mytown.dun", x = 16, y = 16 },
    },
    ```

    `microTileLen` is the number of frames in a subtile of the tileset: 16 for a tileset like the town's, 10 for one
    like the cathedral, catacombs, caves or nest, and 12 for hell. `loadingScreen` is a
    [load screen](../fonts/creating-a-load-screen.md) of its own, given without its extension: `mytownload.cel` and
    `mytownload.pal`, and `mytownloadw.clx` for wide screens. What you leave out is taken from Tristram.

    The game treats your tileset like the one of the town, so two of its rules apply:

    - **Special frames.** `specialCels` is the CEL of the [special frames](../tilesets/special-frames.md), given
        without `.cel`. As in Tristram, the game draws its 18 frames over subtiles 117, 128 to 130, 156 to 158, 160,
        162, 212, 214, 216, 217, 358 and 360. Make a CEL with frames that fit these subtiles, or with 18 empty
        frames if you have none. If it is missing, Tristram's tree tops show up on them.
    - **Uncovered ground.** Subtile 427 fills the map outside your sectors. Make it one that can repeat, or cover
        everything the camera can see. A tileset with fewer subtiles must cover the whole map.

4. **The rest.** Walk your town with the coordinates shown (see
    [Moving a Towner](../npcs/moving-a-towner.md#coordinates)) to place the entries, triggers, portals and towners,
    and set the `bounds` around your map.

Use the shared colors of the palette, 128 to 255, as the game's do, so the players, items and towners look the same
in your town as anywhere else.
