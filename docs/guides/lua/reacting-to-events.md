# Reacting to Game Events

Most of what a script does happens in event handlers: functions the game calls when something happens. Each example
below is a complete `init.lua` you can try on its own (see [First Steps with Lua](first-steps.md) for setting up the
mod), and the table of events is in [First Steps](first-steps.md#events).

## Adria refills your mana

`StoreOpened` happens when a towner's menu opens, with the towner's Lua name. This does the same
as the bundled `adria_refills_mana` mod:

```lua
local events = require("devilutionx.events")
local player = require("devilutionx.player")
local audio = require("devilutionx.audio")

events.StoreOpened.add(function(townerName)
  if townerName ~= "adria" then
    return
  end

  local me = player.self()
  if me ~= nil and me.mana < me.maxMana then
    audio.playSfx(audio.SfxID.CastHealing)
    me:restoreFullMana()
  end
end)
```

## Full healing also restores mana

`OnItemUse` happens when you use an item from the inventory or the belt, before it takes effect. Here a Potion of Full
Healing also fills your mana. The handler returns nothing, so the potion works as usual:

```lua
local events = require("devilutionx.events")
local items = require("devilutionx.items")

events.OnItemUse.add(function(user, item)
  if item.miscId == items.ItemMiscID.FullHeal then
    user:restoreFullMana()
  end
end)
```

`item.miscId` tells what a potion, scroll or elixir does. Others are `Heal`, `Mana`, `FullMana`, `Rejuv`,
`FullRejuv`, `ElixirStr`, `ElixirMag`, `ElixirDex`, `ElixirVit`, `Scroll` and `Book`; the
[Lua API](../../reference/lua-api.md#items) lists them all.

## No elixirs in town

A handler of `OnItemUse` that returns `true` stops the item: it is not used up and has no effect. This mod saves
elixirs for the dungeon:

```lua
local events = require("devilutionx.events")
local items = require("devilutionx.items")
local message = require("devilutionx.message")

local elixirs = {
  [items.ItemMiscID.ElixirStr] = true,
  [items.ItemMiscID.ElixirMag] = true,
  [items.ItemMiscID.ElixirDex] = true,
  [items.ItemMiscID.ElixirVit] = true,
}

events.OnItemUse.add(function(user, item)
  if elixirs[item.miscId] and user:isOnLevel(0) then
    message("Save it for the dungeon.")
    return true
  end
end)
```

Level 0 is the town; the dungeon levels are 1 to 16, and Hellfire's are 17 to 24.

## Crushing blows

`OnMonsterTakeDamage` happens when a monster is hit, before the damage is taken off its life. The damage is in 64ths
of a hit point, while `monster.health` and `monster.maxHealth` are in whole points. This mod shows a floating text
over a monster that loses half its life or more in one hit:

```lua
local events = require("devilutionx.events")
local floatingnumbers = require("devilutionx.floatingnumbers")
local render = require("devilutionx.render")

events.OnMonsterTakeDamage.add(function(monster, damage, damageType)
  if damage / 64 >= monster.maxHealth / 2 then
    floatingnumbers.add("Crushing blow!", monster.position,
      render.UiFlags.ColorRed | render.UiFlags.FontSize24)
  end
end)
```

![A Zombie in the cathedral hit hard enough to show "Crushing blow!" above it](../../assets/images/lua/crushing-blow.png)

The bundled "Floating Numbers - Damage" and "Floating Numbers - XP" mods show every hit and every gain of experience
this way.

## Several handlers

Any number of handlers can listen to one event, from one mod or several, and each is called in the order they were
added. To stop listening, keep the function and pass it to `remove`:

```lua
local function onDraw()
  -- ...
end

events.GameDrawComplete.add(onDraw)
-- later
events.GameDrawComplete.remove(onDraw)
```

A mod can also make events of its own for other mods: `events.registerCustom("MyEvent")` creates
`events.MyEvent`, and `events.MyEvent.trigger(...)` calls its handlers with the arguments.
