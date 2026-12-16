# Monsters

This guide changes how strong a monster is, how it behaves and where it appears, and adds a new monster and a unique
one that leads a pack.

It is about the numbers. For the graphics, see [Creating a Sprite](../sprites/creating-a-sprite.md), for the sounds
[Sounds for a Monster](../sound/monster-sounds.md).

!!! note "DevilutionX 1.6"
    This page is about DevilutionX's development version, which will be released as 1.6.

![The Lord of Splinters, charred and with glowing joints, and three mannequins attack the hero](../../assets/images/data/unique-monster.png)

## Change or add?

- **To change a monster of the game**, copy
    [`monstdat.tsv`](https://github.com/diasurgical/devilutionX/blob/master/assets/txtdata/monsters/monstdat.tsv) to
    `mymod/txtdata/monsters/` and edit its row.
- **To add one**, put it in a file of its own and load it with Lua, as [below](#adding-a-monster). The monsters of the
    game stay as they are, and other mods can add theirs.

Both have the same columns. For a mod that is played with Hellfire, copy [Hellfire's
table](https://github.com/diasurgical/devilutionX/blob/master/mods/hf/txtdata/monsters/monstdat.tsv) instead.

## Where it appears

| Column | Value |
| --- | --- |
| `availability` | `Always`, or `Never` for a monster that isn't placed. `Retail` leaves it out of the shareware version |
| `minDunLvl`, `maxDunLvl` | The first and last dungeon level: 1–4 is the cathedral, 5–8 the catacombs, 9–12 the caves, 13–15 hell. In Hellfire, 17–20 is the hive and 21–24 the crypt |
| `image` | How much room it takes on a level |

Each level picks its monsters at random from those that fit, until the `image` values add up to 4000. So monsters with a
high value leave room for fewer kinds. The ones of the game are between 364 and 2220.

Level 16 always has the same monsters, and levels with a map of their own have the ones on the map. A
[map](../levels/editing-dun-files.md) can only place the monsters of the game, not new ones.

## How strong it is

| Column | Value |
| --- | --- |
| `level` | The level of the monster. It counts for the chance to hit, the experience you gain, and what it drops |
| `hitPointsMinimum`, `hitPointsMaximum` | Each one gets a random number in between. In single player it is halved |
| `armorClass` | How hard it is to hit |
| `toHit` | Its chance to hit |
| `minDamage`, `maxDamage` | The damage of its attack |
| `toHitSpecial`, `minDamageSpecial`, `maxDamageSpecial` | The same for the special attack, if it has one |
| `reducePlayerStrength` and so on | How much each hit takes away from the hero, for good. Only the Black Death does this, with 1 for `reducePlayerMaxHP` |
| `monsterClass` | `Undead`, `Demon` or `Animal`. Some weapons and spells only work on one of them |
| `exp` | The experience for killing it |

The monsters of Diablo have these values. Use them to judge yours:

| First seen on level | `level` | Hit points | `armorClass` | `toHit` | `maxDamage` | `exp` |
| --- | --- | --- | --- | --- | --- | --- |
| 1–4 | 1–9 | 1–50 | 0–40 | 10–70 | 2–22 | 46–604 |
| 5–8 | 9–16 | 20–160 | 30–65 | 40–80 | 9–24 | 448–1500 |
| 9–12 | 16–25 | 55–200 | 30–75 | 55–120 | 18–28 | 1680–3696 |
| 13–15 | 25–30 | 70–225 | 0–85 | 90–130 | 20–35 | 3540–5130 |

The chance to hit you in percent is `toHit` + 30 + 2 × (its level − your level) − your armor class. It is never below
15, and a little more on the last levels.

### Nightmare and hell

You only enter the values for normal. The game works out the others:

| | Nightmare | Hell |
| --- | --- | --- |
| Level | +15 | +30 |
| Hit points | × 3, +100 | × 4, +200 |
| Damage | × 2, +4 | × 4, +6 |
| Armor class | +50 | +80 |
| Chance to hit | +85 | +120 |
| Resistances | `resistance` | `resistanceHell` |

The hit points are halved for single player first, then multiplied. In Hellfire, single player only adds 50 and 100.

Damage, armor class and chance to hit can't be over 255 in the table.

### Resistances

`resistance` and `resistanceHell` are lists of these, separated by commas. Empty is none.

- `RESIST_MAGIC`, `RESIST_FIRE`, `RESIST_LIGHTNING`
- `IMMUNE_MAGIC`, `IMMUNE_FIRE`, `IMMUNE_LIGHTNING`, `IMMUNE_ACID`

Leave at least one kind of damage open, or a sorcerer has no way to kill it.

## How it behaves

`ai` picks one of the game's behaviors:

| `ai` | Behavior |
| --- | --- |
| `Zombie` | Walks slowly towards you once it sees you |
| `SkeletonMelee` | Walks up to you and fights, with pauses. Fits almost everything |
| `SkeletonRanged`, `GoatRanged` | Shoot arrows |
| `GoatMelee` | Circles around you before it attacks |
| `Fallen` | Runs away when another one dies, and shouts to heal and rouse the others |
| `Scavenger` | Eats corpses to heal when it is hurt |
| `Fat` | Like the overlord, slow with a special attack |
| `Rhino` | Charges from a distance |
| `Snake` | Comes in quick bursts |
| `Bat` | Attacks and flies off |
| `Gargoyle` | Stands as a statue until you come near, flies off to heal |
| `Sneak` | Fades out, and attacks when it is close. Give it `HIDDEN` in `abilityFlags` |
| `Butcher` | Comes straight at you and never stops |
| `SkeletonKing` | Like a skeleton, and raises others |
| `Magma`, `Storm`, `Acid`, `BoneDemon` | Throw their missile from a distance, and fight up close |
| `Succubus` | Keeps away and casts blood stars |
| `Mega` | Like the balrog, with inferno |
| `Counselor` | Fades from place to place and casts a spell |

`intelligence` goes from 0 to 3. A higher one waits less and attacks more. For `Counselor` it also picks the spell:
0 is firebolt, 1 charged bolt, 2 lightning and 3 fireball. Don't go over 3.

Some behaviors play the special animation, so the monster needs an [`s`
file](../sprites/creating-a-sprite.md#the-animations-of-a-monster) and `hasSpecial`: `Fallen`, `Scavenger`, `Fat`,
`GoatMelee`, `Gargoyle`, `Sneak`, `SkeletonKing`, `Magma`, `Storm`, `Acid`, `BoneDemon`, `Mega` and `Counselor`. A copy
of the attack will do. The easiest way to a new monster is to copy the row of one that already behaves as you want, and
to make the same animations.

Only give `Magma`, `Storm`, `Acid` and `BoneDemon` to the monsters of the game that have them. The game loads their
missiles just for those, so a new monster crashes it with the first throw. `Succubus`, `Counselor` and the ones with
arrows work for all.

Don't use the ones named after a quest monster, such as `Gharbad` or `Lazarus`, as they wait for their quest. `Golem` and
`FireMan` don't work either.

`abilityFlags` is a list of extras, mostly empty:

| Flag | |
| --- | --- |
| `SEARCH` | Finds its way around walls |
| `CAN_OPEN_DOOR` | Opens doors |
| `HIDDEN` | Starts out of sight, for `Sneak` |
| `KNOCKBACK` | Its hits push you back |

`selectionRegion` is where you can point at it: `Bottom`, `Middle` and `Top` are its tile and the ones over it. Tall
monsters have all three.

## What it drops

`treasure` is empty for a random drop, and `None` for nothing. `Uniq(CLEAVER)` and `Uniq(SKCROWN)` are the Butcher's
Cleaver and the Undead Crown. You can't enter other items.

A random drop is nothing in 59 of 100 cases, gold in 30 and an item in the other 11. Items drop if the monster's
`level` is at least their [`minMonsterLevel`](items.md#the-values-of-an-item). A unique monster always drops equipment
or a book.

## Adding a monster

The example adds the mannequin, with the graphics from [Rendering a Monster](../3d-rendering/rendering-a-monster.md).

1. Make the file `mymod/txtdata/monsters/mymonsters.tsv`. Copy the first line of `monstdat.tsv` into it, then the row
    of a monster that comes close, here the skeleton `MT_WSKELAX`.
2. Give it an id and a name of its own, and change the values:

    | Column | Value |
    | --- | --- |
    | `_monster_id` | `MT_MANNEQUIN` |
    | `name` | `Mannequin` |
    | `assetsSuffix` | `mannequin\mannequin` |
    | `trnFile` | |
    | `image` | `600` |
    | `hasSpecial` | `false` |
    | `frames[6]` | `12,8,14,7,16,0` |
    | `rate[6]` | `3,1,1,1,1,1` |
    | `minDunLvl`, `maxDunLvl` | `1`, `3` |
    | `level` | `2` |
    | `hitPointsMinimum`, `hitPointsMaximum` | `6`, `10` |
    | `ai`, `intelligence` | `SkeletonMelee`, `1` |
    | `toHit`, `minDamage`, `maxDamage` | `25`, `2`, `6` |
    | `armorClass` | `10` |
    | `resistance` | `RESIST_MAGIC` |
    | `resistanceHell` | `IMMUNE_MAGIC,RESIST_LIGHTNING` |
    | `exp` | `70` |

3. Load the file in `mymod/lua/mods/mymod/init.lua`:

    ```lua
    local events = require("devilutionx.events")
    local monsters = require("devilutionx.monsters")

    events.MonsterDataLoaded.add(function()
      monsters.addMonsterDataFromTsv("txtdata\\monsters\\mymonsters.tsv")
    end)
    ```

Start the id with something from the name of your mod. With the id of a monster of the game, your row replaces that
monster. If two mods add the same new id, the game stops with an error.

There is room for 62 new monsters, for all mods together.

Several monsters can share their graphics, each with its own [TRN file](../palettes/trn-files.md) in `trnFile`:

- Give them all the same `hasSpecial` and the same number of `frames`. The game loads the files once for all of them,
    and crashes if one lacks an animation that another has.
- No more than 8 of them can be on one level. For more, make a copy of the files with another name.

## Unique monsters

A unique monster is a stronger version of another one, with a name, its own color and often a pack of followers. They are
in `monsters/unique_monstdat.tsv`:

| Column | Value |
| --- | --- |
| `type` | The id of the monster it is based on. The graphics, sounds and everything not listed here come from it |
| `name` | The name |
| `trn` | The [TRN file](../palettes/trn-files.md) it is colored with, in `monsters/monsters` without `.trn`. It has to exist |
| `level` | The dungeon level it is on. 0 is for quests |
| `maxHp` | Hit points, also halved in single player |
| `ai`, `intelligence`, `resistance` | As above |
| `minDamage`, `maxDamage` | The damage of all its attacks |
| `monsterPack` | `None`, `Independent` for a pack that goes its own way, or `Leashed` for one that stays with its leader |
| `customToHit`, `customArmorClass` | 0 for the ones of its type |
| `talkMessage` | Leave it empty. It is for quest monsters that talk |

It only appears if its type was picked for the level, so `level` should be within `minDunLvl` and `maxDunLvl` of the
type. Even then it isn't in every game.

The pack are monsters of the same type, with twice the hit points and the intelligence of their leader.

To add one, make a file with the header of `unique_monstdat.tsv` and your rows. This is a leader for the mannequins:

| Column | Value |
| --- | --- |
| `type` | `MT_MANNEQUIN` |
| `name` | `Lord of Splinters` |
| `trn` | `splinters` |
| `level` | `2` |
| `maxHp` | `60` |
| `ai`, `intelligence` | `SkeletonMelee`, `3` |
| `minDamage`, `maxDamage` | `4`, `10` |
| `resistance` | `RESIST_LIGHTNING` |
| `monsterPack` | `Leashed` |

The other numbers are 0.

Its colors are in `mymod/monsters/monsters/splinters.trn`. It turns the light wood (192–207) into the dark end of the
grays (246–254), and the red of the joints and the club (160–175 and 208–239) into bright orange (152–158). See
[Creating and editing a translation](../palettes/trn-files.md#creating-and-editing-a-translation) for how to make one.
You can also use one of the game's, such as `bng`, but those are made for the colors of other monsters and may change
little on yours.

Load the file with:

```lua
events.UniqueMonsterDataLoaded.add(function()
  monsters.addUniqueMonsterDataFromTsv("txtdata\\monsters\\myuniques.tsv")
end)
```

If you change `unique_monstdat.tsv` itself, keep the rows in order. The quests find their monsters by position.

## Trying it

In a [debug build](../debug-mode/testing-with-the-console.md), go to a dungeon level and call them:

```lua
dev.player.god(true)
dev.monsters.spawn("Mannequin", 3)
dev.monsters.spawnUnique("Lord of Splinters")
```

Point at a unique monster to see its resistances. Called like this, it comes without its pack. To see where your
monsters end up on their own, start a few new games.

To see the new monster in the tool's Variant selector and with the right colors, add it to the [game
data](../../getting-started/mod-setup.md#monsters) as well.
