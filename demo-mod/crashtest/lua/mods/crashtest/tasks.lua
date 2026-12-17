-- Two small tasks: Ogden wants dummies taken apart, and Pepin collects their heads
local audio = require("devilutionx.audio")
local events = require("devilutionx.events")
local items = require("devilutionx.items")
local message = require("devilutionx.message")
local monsters = require("devilutionx.monsters")
local player = require("devilutionx.player")
local towners = require("devilutionx.towners")
local tr = require("mods.crashtest.texts")

-- Saved games know the items by these numbers
local CONTRACT = 52200
local HEAD = 52201

events.ItemDataLoaded.add(function()
  local head = items.registerCursorGraphic("data\\inv\\dummies\\head", 28)
  items.registerDropGraphic(head, "items\\dummies\\head", 13)

  items.addItemData({
    {
      name = tr("Test Contract"),
      class = items.ItemClass.Quest,
      equipType = items.ItemEquipType.Unequipable,
      itemType = items.ItemType.Misc,
      cursorGraphic = 96, -- a scroll of the game
      dropRate = 0,
    },
    {
      name = tr("Loose Head"),
      class = items.ItemClass.Quest,
      equipType = items.ItemEquipType.Unequipable,
      itemType = items.ItemType.Misc,
      cursorGraphic = head,
      dropRate = 0,
    },
  }, CONTRACT)
end)

-- Ogden: take 20 dummies apart

local NEEDED = 20

-- Everything in the dungeon is a dummy, so all kinds count
local function broken()
  local total = 0
  local id = 0
  while monsters.getNameByTypeId(id) do
    total = total + monsters.getTypeKillCount(id)
    id = id + 1
  end
  return total
end

towners.addDialogOption("ogden",
  function()
    if player.self():hasItem(items.getItemIndex(CONTRACT)) then
      if broken() >= NEEDED then
        return tr("The tests are done")
      end
      return string.format(tr("Dummies: %d of %d"), broken(), NEEDED)
    elseif broken() < NEEDED then
      return tr("Do you have work for me?")
    end
  end,
  function()
    local me = player.self()
    local contract = items.getItemIndex(CONTRACT)

    if not me:hasItem(contract) then
      if me:addItem(contract) then
        message(string.format(tr("Ogden: We need to know what they can take. Crash %d dummies."), NEEDED))
      else
        message(tr("Ogden: Make some room in your pack first."))
      end
    elseif broken() < NEEDED then
      message(tr("Ogden: That isn't enough for a report."))
    else
      me:removeItem(contract, 99)
      me:addItem(items.ItemIndex.FullHeal)
      me:addExperience(500)
      audio.playSfx(audio.SfxID.CastHealing)
      message(tr("Ogden: Not one passed the test. Splendid work!"))
    end
  end
)

-- Pepin: a potion for every head

events.OnMonsterTakeDamage.add(function(monster, damage)
  if monster.hasNoLife or damage / 64 < monster.health then
    return
  end
  if math.random(6) == 1 then
    items.spawnQuestItem(items.getItemIndex(HEAD), monster.position)
  end
end)

towners.addDialogOption("pepin",
  function()
    if player.self():hasItem(items.getItemIndex(HEAD)) then
      return tr("Trade heads for potions")
    end
  end,
  function()
    local me = player.self()
    local count = me:removeItem(items.getItemIndex(HEAD), 99)
    me:addItem(items.ItemIndex.Heal, count)
    message(string.format(tr("Pepin: %d of them! I will put them back on."), count))
  end
)
