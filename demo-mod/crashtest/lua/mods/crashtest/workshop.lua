-- The Workshop, a town of its own. It uses the tileset of the cathedral, with a brighter palette
local log = require("devilutionx.log")
local towners = require("devilutionx.towners")
local towns = require("devilutionx.towns")
local tr = require("mods.crashtest.texts")

-- Saved games know the town by this number
local WORKSHOP = 52

local id = towns.register({
  townId = WORKSHOP,
  name = tr("The Workshop"),
  assets = {
    dungeonCel = "levels\\l1data\\l1.cel",
    min = "levels\\l1data\\l1.min",
    megaTile = "levels\\l1data\\l1.til",
    sol = "levels\\l1data\\l1.sol",
    specialCels = "levels\\workshop\\workshops",
    palette = "levels\\workshop\\workshop.pal",
    microTileLen = 10,
    loadingScreen = "levels\\workshop\\workshopload",
  },
  sectors = {
    { path = "levels\\workshop\\workshop.dun", x = 16, y = 16 },
  },
  bounds = { min = { x = 26, y = 26 }, max = { x = 86, y = 72 } },
  entries = {
    { type = "main", x = 55, y = 58 },
    { type = "townswitch", x = 55, y = 58 },
    { type = "prev", x = 75, y = 58 },
  },
  triggers = {
    { x = 75, y = 56, kind = "nextlevel", name = tr("the test track") },
  },
  portals = { { x = 70, y = 53 }, { x = 70, y = 55 }, { x = 70, y = 57 }, { x = 70, y = 59 } },
  npcs = {
    -- the hall
    { role = "tavern", x = 51, y = 51 },
    { role = "storyteller", x = 57, y = 49 },
    { role = "smith", x = 61, y = 53 },
    -- the storeroom
    { role = "healer", x = 55, y = 37 },
    { role = "witch", x = 59, y = 41 },
    -- the paint shop
    { role = "barmaid", x = 38, y = 53 },
    { role = "boy", x = 37, y = 57 },
    { role = "drunk", x = 49, y = 62, name = tr("Farnham the Test Subject"), gossip = { "TEXT_FARNHAM2", "TEXT_FARNHAM3" } },
  },
})

if id == nil then
  log.error("The Workshop could not be registered")
end

towners.addDialogOption("ogden",
  function()
    if towns.current() == WORKSHOP then
      return tr("Back to Tristram")
    end
    return tr("Visit the Workshop")
  end,
  function()
    if towns.current() == WORKSHOP then
      towns.travel(0)
    else
      towns.travel(WORKSHOP)
    end
  end
)
