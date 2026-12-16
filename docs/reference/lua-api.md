# Lua API

The modules a DevilutionX mod script can `require`, as of DevilutionX's development version (1.6). Start with
[First Steps with Lua](../guides/lua/first-steps.md) for how scripts are set up and run.

```lua
local player = require("devilutionx.player")
```

Life, mana and hit points are in whole points, except the damage passed to the damage events, which is in 64ths of
a point. Positions are tiles of the map (see [Coordinates](../guides/npcs/moving-a-towner.md#coordinates)); a
position has `.x` and `.y`.

## events

`devilutionx.events`. Each event has `add(fn)`, `remove(fn)` and `trigger(...)`. See
[Events](../guides/lua/first-steps.md#events) for when each one happens and its arguments, and
[Reacting to Game Events](../guides/lua/reacting-to-events.md) for examples.

| Event | Arguments |
| --- | --- |
| `LoadModsComplete` | |
| `GameStart` | |
| `GameDrawComplete` | |
| `StoreOpened` | towner name |
| `OnMonsterTakeDamage` | monster, damage, damage type |
| `OnPlayerTakeDamage` | player, damage, damage type |
| `OnPlayerGainExperience` | player, experience |
| `OnItemUse` | player, item. Return `true` to stop the item. |
| `ItemDataLoaded`, `UniqueItemDataLoaded` | |
| `MonsterDataLoaded`, `UniqueMonsterDataLoaded` | |
| `PlayerDataLoaded` | |

`events.registerCustom(name)` creates an event of your own, `events[name]`.

## player

`devilutionx.player`

| | |
| --- | --- |
| `self()` | Your own player |
| `walk_to(x, y)` | Makes your player walk to a tile |
| `addClassDataFromTsv(path)` | Adds the classes of a `classdat.tsv`-style file. Call it in a `PlayerDataLoaded` handler. See [Adding a class](../guides/data/classes-and-spells.md#adding-a-class). |
| `HeroSpeech` | The lines a hero can say, for `say` |

A player has:

| | |
| --- | --- |
| `name`, `id`, `position` | Read only |
| `characterLevel` | Can be changed |
| `mana`, `maxMana` | Read only |
| `addExperience(experience, monsterLevel)` | `monsterLevel` is optional |
| `addItem(itemId, count)` | Adds items of an `items.ItemIndex` to the inventory; false if there is no room |
| `hasItem(itemId)` | Whether the inventory or belt holds one |
| `removeItem(itemId, count)` | Removes them; returns how many were removed |
| `restoreFullLife()`, `restoreFullMana()` | |
| `isOnLevel(level)` | Whether the player is on a dungeon level, 0 is the town |
| `say(speech)` | Says a `player.HeroSpeech` line |

## towners

`devilutionx.towners`. See [Adding a Dialog Option to a Towner](../guides/lua/towner-dialog-option.md).

| | |
| --- | --- |
| `addDialogOption(towner, label, select)` | Adds an option to a towner's menu. `towner` is a Lua name of [How Towners Work](../guides/npcs/how-towners-work.md#the-towners), such as `"cain"`. `label()` returns its text, or nil to hide it; `select()` is called when it's chosen. |

## towns

`devilutionx.towns`. See [Creating a Town](../guides/lua/creating-a-town.md).

| | |
| --- | --- |
| `register(config)` | Registers a town and returns its id, or nil |
| `travel(townId)` | Takes the player (in multiplayer, every player) to a town. 0 is Tristram. |
| `current()` | The id of the town the player is in |
| `exists(townId)` | Whether a town is registered |

## game

`devilutionx.game`

| | |
| --- | --- |
| `isQuestDone(quest)` | Whether a `game.QuestID` quest is done, e.g. `game.QuestID.BUTCHER` |
| `endGame()` | Ends the game with the victory ending |

## items

`devilutionx.items`

| | |
| --- | --- |
| `addItemData(list, baseMappingId)` | Adds item types from a list of tables with the columns of `itemdat.tsv` |
| `addUniqueItemData(list, baseMappingId)` | Adds unique items from a list of tables with the columns of `unique_itemdat.tsv` |
| `addItemDataFromTsv(path, baseMappingId)`, `addUniqueItemDataFromTsv(path, baseMappingId)` | The same from a TSV file of the mod |
| `getItemIndex(mappingId)` | The `ItemIndex` of an added item |
| `spawnQuestItem(itemIndex, position, sendmsg)` | Drops a new item on the floor near a position |
| `registerCursorGraphic(path, width)` | Loads an inventory graphic and returns its number, for `cursorGraphic` |
| `registerDropGraphic(cursorGraphic, path, numFrames)` | Loads the animation of the item when it drops |
| `registerItemSounds(cursorGraphic, invSound, dropSound)` | Sounds of the item, from `audio.SfxID` |

Add item data in an `ItemDataLoaded` handler, and unique items in a `UniqueItemDataLoaded` one. See
[Items](../guides/data/items.md) for an example. The module also has the enums `ItemIndex`, `ItemType`, `ItemClass`,
`ItemEquipType`, `ItemMiscID`, `SpellID`, `ItemEffectType`, `ItemSpecialEffect` and `ItemSpecialEffectHf`.

An item has, among others, `name`, `type`, `class`, `miscId`, `spell`, `value`, `minDam`, `maxDam`, `AC`,
`durability`, `maxDur`, `charges`, `maxCharges`, `identified` and `IDidx`, and the checks `isEmpty()`, `isWeapon()`,
`isArmor()`, `isScroll()`, `isUsable()` and others. `ItemMiscID` has `FullHeal`, `Heal`, `Mana`, `FullMana`,
`ElixirStr`, `ElixirMag`, `ElixirDex`, `ElixirVit`, `Rejuv`, `FullRejuv`, `Scroll`, `ScrollT`, `Staff`, `Book`,
`Ring`, `Amulet` and `Unique`.

## monsters

`devilutionx.monsters`

| | |
| --- | --- |
| `addMonsterDataFromTsv(path)`, `addUniqueMonsterDataFromTsv(path)` | Adds monsters from a TSV file of the mod. Call them in a `MonsterDataLoaded` or `UniqueMonsterDataLoaded` handler. See [Adding a monster](../guides/data/monsters.md#adding-a-monster). |
| `getNameByTypeId(typeId)` | The name of a monster type |
| `getTypeKillCount(typeId)` | How many of the type the player has killed |
| `getTypeHpRange(typeId)` | Its least and most hit points, as two values |
| `getTypeResistances(typeId)` | A table of its resistances and immunities |
| `getHovered()` | The monster under the cursor, or nil. Only use it in the dungeon, in town the cursor finds towners. |
| `Resistance` | The flags for `setResistance` |

A monster has `position`, `id`, `typeId`, `name`, `health`, `maxHealth`, `level`, `minDamage`, `maxDamage`,
`armorClass`, `toHit`, `resistance`, `monsterClass` and the flags `isUnique`, `isQuestMonster`, `isActive`, `isLit`,
`isHidden`, `hasNoLife` and `hasRangedAttack`. It can be changed with `setHitPoints`, `setMaxHitPoints`,
`setMinDamage`, `setMaxDamage`, `setArmorClass` and `setResistance`, and asked `distanceTo(player)`,
`hasLineOfSightTo(monster)` and `hasLineOfSightToPlayer(player)`.

## render

`devilutionx.render`. Draw in a `GameDrawComplete` handler.

| | |
| --- | --- |
| `string(text, x, y)` | Draws text at a position in screen pixels |
| `screen_width()`, `screen_height()` | The size of the screen |
| `UiFlags` | Text sizes and colors, combined with Lua's bitwise or: `FontSize12`, `FontSize24`, `FontSize30`, `ColorWhite`, `ColorRed`, `ColorGold`, `ColorBlue`, ... |

## floatingnumbers

`devilutionx.floatingnumbers`

| | |
| --- | --- |
| `add(text, position, style, id, reverseDirection)` | Shows text that floats up from a tile. `style` is `render.UiFlags`. A text added within a tenth of a second of one with the same `id` replaces it. |

## audio

`devilutionx.audio`

| | |
| --- | --- |
| `playSfx(id)` | Plays a sound, from `audio.SfxID`, e.g. `audio.SfxID.CastHealing` |
| `playSfxLoc(id, x, y)` | Plays a sound at a tile, quieter when it's farther away |

## message, log and system

| | |
| --- | --- |
| `require("devilutionx.message")(text)` | Shows a line of text in the game |
| `log.info(text, ...)`, `log.warn`, `log.error`, `log.debug`, `log.verbose` | Writes to the log; `{}` in the text is replaced by the next value |
| `system.get_ticks()` | Milliseconds since the game started |
| `system.promptText(prompt, maxLength, onFinish)` | Asks the player to type a text; `onFinish(text)` gets it, or nil if the player pressed Escape |

## i18n

`devilutionx.i18n`: `language_code()`, `translate(text)`, `plural_translate(singular, plural, count)`,
`particular_translate(context, text)` and `is_small_font_tall()`, to show text in the player's language. See
[Translating a Mod](../guides/lua/translating-a-mod.md).

## Others

- `devilutionx.version` is the version of the game, as a string.
- `devilutionx.hellfire` has `loadData()` and `enable()`, which the Hellfire mod uses to turn the game into Hellfire.
- `devilutionx.dev` is only in debug builds, with commands for testing. Mods must not use it, see [The Debug
  Build](../guides/debug-mode/debug-build.md).
- `inspect` turns any value into readable text, for the log: `log.info("{}", inspect(value))`.
