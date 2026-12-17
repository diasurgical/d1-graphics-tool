-- Small changes that only need an event or a dialog option
local audio = require("devilutionx.audio")
local events = require("devilutionx.events")
local floatingnumbers = require("devilutionx.floatingnumbers")
local items = require("devilutionx.items")
local message = require("devilutionx.message")
local player = require("devilutionx.player")
local render = require("devilutionx.render")
local towners = require("devilutionx.towners")
local tr = require("mods.crashtest.texts")

-- A new hero can ask Gillian for a club. Griswold would fit better, but his menu has no room for another line
local PRACTICE_CLUB = 52000

towners.addDialogOption("gillian",
  function()
    local me = player.self()
    if me.characterLevel == 1 and not me:hasItem(items.getItemIndex(PRACTICE_CLUB)) then
      return tr("Do you have a club for me?")
    end
  end,
  function()
    if player.self():addItem(items.getItemIndex(PRACTICE_CLUB)) then
      message(tr("Gillian: Swing it, and tell me what breaks first."))
    end
  end
)

towners.addDialogOption("cain",
  function()
    local me = player.self()
    if me.mana < me.maxMana then
      return tr("Restore my mana")
    end
  end,
  function()
    audio.playSfx(audio.SfxID.CastHealing)
    player.self():restoreFullMana()
  end
)

-- A Potion of Full Healing also restores mana
events.OnItemUse.add(function(user, item)
  if item.miscId == items.ItemMiscID.FullHeal then
    user:restoreFullMana()
  end
end)

-- A hit that takes half of the life of a dummy or more
events.OnMonsterTakeDamage.add(function(monster, damage)
  if damage / 64 >= monster.maxHealth / 2 then
    floatingnumbers.add(tr("Crash!"), monster.position, render.UiFlags.ColorRed | render.UiFlags.FontSize24)
  end
end)
