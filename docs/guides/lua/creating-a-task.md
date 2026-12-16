# Creating a Task

A script can't add a quest to the quest log, but it can give a towner something to ask for. This guide makes two tasks:
Ogden wants 20 skeletons gone, and Pepin gives a potion for every rotten brain you bring.

![Ogden's menu with "Skeletons: 4 of 20" above "Leave the tavern"](../../assets/images/lua/task-ogden.png)

You need a mod with a script, see [First Steps with Lua](first-steps.md), and should know how to [add a dialog
option](towner-dialog-option.md). To change the quests of the game instead, see [Quests](../data/quests.md).

## Remembering the task

A script can't save anything. When the game is loaded again, everything in its variables is gone. So a task has to be
built on what the game saves itself:

- **The items** the hero carries. An item of your own can stand for a task that was accepted.
- **The kills** of each kind of monster, only in single player.
- **The quests** of the game that are done, and the level of the hero.

Ogden's task uses a contract. You get it when you accept, and give it back for the reward. With the number of kills,
the script always knows where you are:

| Contract | Kills | |
| --- | --- | --- |
| No | Under 20 | The task is offered |
| Yes | Under 20 | It is under way |
| Yes | 20 or more | The reward is ready |
| No | 20 or more | It is done, and isn't offered again |

## The items

Start `mymod/lua/mods/mymod/init.lua` with the modules and the two items of the tasks:

```lua
local events = require("devilutionx.events")
local items = require("devilutionx.items")
local message = require("devilutionx.message")
local monsters = require("devilutionx.monsters")
local player = require("devilutionx.player")
local towners = require("devilutionx.towners")
```

```lua
local CONTRACT = 52200
local BRAIN = 52201

events.ItemDataLoaded.add(function()
  items.addItemData({
    {
      name = "Ogden's Contract",
      class = items.ItemClass.Quest,
      equipType = items.ItemEquipType.Unequipable,
      itemType = items.ItemType.Misc,
      cursorGraphic = 96,
      dropRate = 0,
    },
    {
      name = "Rotten Brain",
      class = items.ItemClass.Quest,
      equipType = items.ItemEquipType.Unequipable,
      itemType = items.ItemType.Misc,
      cursorGraphic = 40,
      dropRate = 0,
    },
  }, CONTRACT)
end)
```

- With the class `Quest` no towner buys them, and with `dropRate` 0 they are never found by chance.
- `cursorGraphic` is the icon by its number: 96 is a map, 40 a brain. The numbers are in
    [`itemdat.h`](https://github.com/diasurgical/devilutionX/blob/master/Source/tables/itemdat.h). You can also use [an
    icon of your own](../data/items.md#adding-an-item).
- 52200 is the number of the first item, 52201 of the second. Pick your own, and [never change
    them](../data/items.md#the-number-at-the-end).

`items.getItemIndex` turns such a number into what the other functions need. Call it in your functions and not at the
top of the script, as the items don't exist yet when the script runs.

## Kill 20 skeletons

Count the kills first:

```lua
local NEEDED = 20
local skeletons = { 8, 9, 20, 21, 24, 25 }

local function killed()
  local total = 0
  for _, id in ipairs(skeletons) do
    total = total + monsters.getTypeKillCount(id)
  end
  return total
end
```

`getTypeKillCount` takes the number of a monster: its row in
[`monstdat.tsv`](https://github.com/diasurgical/devilutionX/blob/master/assets/txtdata/monsters/monstdat.tsv), where the
first one below the header is 0. These are the Skeletons, Corpse Axes, Corpse Bows and Captains of the first levels.
Always count several kinds. Each game picks its monsters at random, so a single one may not be there at all.

A monster [that you added](../data/monsters.md#adding-a-monster) has no fixed number. Look it up by its name:

```lua
local function findMonster(wanted)
  local id = 0
  local name = monsters.getNameByTypeId(id)
  while name do
    if name == wanted then
      return id
    end
    id = id + 1
    name = monsters.getNameByTypeId(id)
  end
end
```

Then add Ogden's option. The first function picks the text for each step, the second one does what belongs to it:

```lua
towners.addDialogOption("ogden",
  function()
    if player.self():hasItem(items.getItemIndex(CONTRACT)) then
      if killed() >= NEEDED then
        return "The skeletons are gone"
      end
      return string.format("Skeletons: %d of %d", killed(), NEEDED)
    elseif killed() < NEEDED then
      return "Do you have work for me?"
    end
  end,
  function()
    local me = player.self()
    local contract = items.getItemIndex(CONTRACT)

    if not me:hasItem(contract) then
      if me:addItem(contract) then
        message(string.format("Ogden: The dead scare off my guests. Put %d skeletons to rest.", NEEDED))
      else
        message("Ogden: Make some room in your pack first.")
      end
    elseif killed() < NEEDED then
      message("Ogden: I still hear bones rattling at night.")
    else
      me:removeItem(contract, 99)
      me:addItem(items.ItemIndex.FullHeal)
      me:addExperience(500)
      message("Ogden: Quiet at last! Take this, with my thanks.")
    end
  end
)
```

- `addItem` returns `false` if the inventory is full, so the task isn't lost when there is no room for the contract.
- The contract is removed before the reward is added. That makes room for it. Keep the reward no larger than what you
    take, or check for room as well.
- `99` takes all contracts, in case the player dropped one and asked for another.
- `items.ItemIndex` has the items of the game you can give. For others, add an item of your own. Don't give
    `Gold`: in town it is an empty pile. Use experience or something to sell.

The task can only be taken before the 20 kills are reached, so ask for more than a player has killed when they first
talk to Ogden.

## Bring an item

The second task needs no state: whoever brings a brain gets a potion, as often as they like. That also makes it work in
multiplayer.

Zombies should drop the brains. There is no event for a monster that dies, but `OnMonsterTakeDamage` comes just before
the damage counts, so the script can tell that this hit is the last one:

```lua
events.OnMonsterTakeDamage.add(function(monster, damage)
  if monster.typeId > 3 or monster.hasNoLife or damage / 64 < monster.health then
    return
  end
  if math.random(3) == 1 then
    items.spawnQuestItem(items.getItemIndex(BRAIN), monster.position)
  end
end)
```

The first four monsters of the table are the zombies. `damage` is in 64ths of a hit point, and one in three drops a
brain. To let a single monster drop it, check `monster.name` instead.

Pepin takes them all at once:

```lua
towners.addDialogOption("pepin",
  function()
    if player.self():hasItem(items.getItemIndex(BRAIN)) then
      return "Trade brains for potions"
    end
  end,
  function()
    local me = player.self()
    local count = me:removeItem(items.getItemIndex(BRAIN), 99)
    me:addItem(items.ItemIndex.Heal, count)
    message(string.format("Pepin: %d of them! These will help me cure the sick.", count))
  end
)
```

![Pepin's menu with "Trade brains for potions"](../../assets/images/lua/task-pepin.png)

`removeItem` returns how many it took, and each one is worth a potion. A script can't count the items without taking
them, so a trade for each item is easier than "bring me five".

## Good to know

- **What the towner says** is a line of text above the control panel. A script can't open the large window with a
    speech.
- **Pick a towner with room.** Griswold's menu can be full, and Adria has one line left. Options that don't fit aren't
    shown.
- **A new game keeps the items** of the hero, so also the contract. The kills start at 0 again, but only after
    DevilutionX was restarted. Without that, a new game goes on with the count of the last one.
- **In multiplayer** the kills aren't saved, so use a task with an item there.
- **Don't take equipment.** `removeItem` goes by the kind of item. If a towner wants clubs, it also takes the magic one
    the player wanted to keep.
- **In other languages:** see [Translating a Mod](translating-a-mod.md).

## Trying it

Set `NEEDED` to 3 for a quick test. In a [debug build](../debug-mode/testing-with-the-console.md), talk to Ogden, then
go down and call the monsters:

```lua
dev.towners.talk("ogden")
dev.player.god(true)
dev.level.warp.dungeon(1)
```

```lua
dev.monsters.spawn("Skeleton", 3)
dev.monsters.spawn("Zombie", 3)
```

Also save and load the game in the middle of the task, and check that it goes on where it was.
