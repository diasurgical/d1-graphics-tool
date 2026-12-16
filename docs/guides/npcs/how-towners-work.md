# How Towners Work

!!! note "DevilutionX 1.6"
    The towner data file and the Lua modules described in the NPC and Lua guides are part of DevilutionX's
    development version, which will be released as 1.6. They are not in 1.5 or older.

The people and animals of the town are called towners. In DevilutionX each towner is a row of a data file, a sprite,
and a behavior that the game provides. A mod can move them, rename them, give them other sprites or animations, and
change what they say. It can't give them new behavior: what happens when you talk to Griswold is part of the game.

## The data file

The towners of Tristram are listed in `txtdata/towners/towners.tsv`, a table with one towner per row and tabs between
the columns. DevilutionX keeps it in `assets/txtdata/towners/` of its source code. To change it, copy it into your mod
at the same path, `mymod/txtdata/towners/towners.tsv`, and edit the copy. The game then reads your copy instead.

| Column | What it is |
| --- | --- |
| `type` | Which towner this is, e.g. `TOWN_SMITH`. Selects the behavior: talking to a `TOWN_SMITH` opens the smith's store. |
| `name` | The full name, shown when the cursor is over the towner: `Griswold the Blacksmith`. |
| `shortName` | The name in menus such as "Talk to Griswold". Empty uses `name`. |
| `position_x`, `position_y` | The tile the towner stands on. See [Moving a Towner](moving-a-towner.md). |
| `direction` | Which way the towner faces. Only the cows use it, the others have a sprite for one direction. |
| `animWidth` | The width of the frames, in pixels: 96 for people, 128 for cows. |
| `animPath` | The sprite, without `.cel`: `towners\smith\smithn` is `towners/smith/smithn.cel`. |
| `animFrames` | How many frames the sprite has. |
| `animDelay` | How many game ticks each step of the animation lasts. |
| `gossipTexts` | The speeches the towner can gossip with, separated by commas. One is picked each time the town loads. |
| `animOrder` | The order the frames are played in. Empty plays them from first to last. See [Animation Order](animation-order.md). |

A game tick is 50 ms at normal game speed, so there are 20 in a second. Griswold's `animDelay` of 3 shows each frame
for 150 ms.

The game reads the file each time it loads the town. With your mod in a folder, save the file, go down the stairs
and back up, and the town has your changes.

## The towners

| Towner | `type` | Lua name | Role |
| --- | --- | --- | --- |
| Griswold the Blacksmith | `TOWN_SMITH` | `griswold` | `smith` |
| Pepin the Healer | `TOWN_HEALER` | `pepin` | `healer` |
| Wounded Townsman | `TOWN_DEADGUY` | `deadguy` | `deadguy` |
| Ogden the Tavern owner | `TOWN_TAVERN` | `ogden` | `tavern` |
| Cain the Elder | `TOWN_STORY` | `cain` | `storyteller` |
| Farnham the Drunk | `TOWN_DRUNK` | `farnham` | `drunk` |
| Adria the Witch | `TOWN_WITCH` | `adria` | `witch` |
| Gillian the Barmaid | `TOWN_BMAID` | `gillian` | `barmaid` |
| Wirt the Peg-legged boy | `TOWN_PEGBOY` | `wirt` | `boy` |
| Cow | `TOWN_COW` | `cow` | `cow` |
| Lester the Farmer (Hellfire) | `TOWN_FARMER` | `lester` | `farmer` |
| Complete Nut (Hellfire) | `TOWN_COWFARM` | `nut` | `cowfarmer` |
| Celia (Hellfire) | `TOWN_GIRL` | `celia` | `girl` |

The Lua name is how [Lua scripts](../lua/first-steps.md) refer to a towner, and the role is how a
[town made in Lua](../lua/creating-a-town.md) places one.

Some towners only appear at times. The wounded townsman is there until the Butcher quest is done. Lester, the
Complete Nut and Celia are Hellfire's: the Hellfire mod's own `towners.tsv` adds their rows. The Complete Nut takes
Lester's place when the Cow Quest setting is on. Celia needs the Theo Quest setting, and appears once you have been in
the nest. The cows are three rows of their own, one per cow.

## The sprite

A towner's sprite is a CEL file with one group of frames, all 96 pixels wide. Open it in the tool like any other
sprite, e.g. `towners/smith/smithn.cel` from `DIABDAT.MPQ` (see [Opening an MPQ](../../getting-started/opening-mpq.md)).
The tool shows it with `town.pal`, the palette of the town.

The cows are the exception: all three share `towners/animals/cow.cel`, which has a group of 12 frames for each of the
8 directions, 128 pixels wide. Their `direction` picks the group. The Complete Nut also picks his own sprite, which
changes when his quest is done, so his `animPath` is not used.

## Colors

Towners use the shared colors of the palette, indices 128 to 255, and black (see
[The Palette](../palettes/the-palette.md)). Keep to these in a new towner sprite. The town's own colors, 0 to 127,
work in Tristram, but a mod town with its own palette has other colors there, and the towner would change color in
it. Check with "Show all frames hits" in the Palette panel: nothing between 1 and 127 should be used.

## The shadow

Every towner has a shadow in its frames, drawn under the feet of the first frame. A new towner sprite needs one too:
see [Fake Sprite Shadows](../sprites/shadows.md).

## What you can change

- Where a towner stands: [Moving a Towner](moving-a-towner.md).
- How a towner moves: [Animation Order](animation-order.md).
- What a towner looks like: [Replacing a Towner's Sprite](replacing-a-towner-sprite.md).
- A name and gossip: the `name`, `shortName` and `gossipTexts` columns. The speeches are listed in
  `txtdata/text/textdat.tsv`.
- What a towner says about a quest: `txtdata/towners/quest_dialog.tsv`, with a row per towner and a column per quest.
- New options when you talk to a towner: [Adding a Dialog Option](../lua/towner-dialog-option.md).
- Towners in a town of your own: [Creating a Town](../lua/creating-a-town.md).
