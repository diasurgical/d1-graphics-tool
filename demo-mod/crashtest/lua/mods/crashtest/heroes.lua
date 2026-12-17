-- The heroes of the mod, the Templar and the Inspector. The ones of the game are turned off in their attributes.tsv
local events = require("devilutionx.events")
local player = require("devilutionx.player")

-- Saved games know the classes by their number, so only add to the end
events.PlayerDataLoaded.add(function()
  player.addClassDataFromTsv("txtdata\\classes\\heroes.tsv")
end)
