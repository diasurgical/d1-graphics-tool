-- The dummies and their unique versions. Their names are in a table for each language
local events = require("devilutionx.events")
local i18n = require("devilutionx.i18n")
local monsters = require("devilutionx.monsters")

local suffix = ({ da = "_da", de = "_de" })[i18n.language_code()] or ""

events.MonsterDataLoaded.add(function()
  monsters.addMonsterDataFromTsv("txtdata\\monsters\\dummies" .. suffix .. ".tsv")
end)

events.UniqueMonsterDataLoaded.add(function()
  monsters.addUniqueMonsterDataFromTsv("txtdata\\monsters\\unique_dummies" .. suffix .. ".tsv")
end)
