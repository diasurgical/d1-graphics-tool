# Translating a Mod

DevilutionX ships translations for the base game. Supply your own translations so mod text, such as a new
dialogue option, follows the player's language setting.

![Cain's menu in German, with the option of the mod in German as well](../../assets/images/lua/cain-german.png)

You need a mod with a script, see [First Steps with Lua](first-steps.md).

## The texts

Create `mymod/lua/mods/mymod/texts.lua` to hold the translations and look them up.

```lua
local i18n = require("devilutionx.i18n")

local texts = {
  de = {
    ["Restore my mana"] = "Mein Mana auffüllen",
    ["Ironwood Club"] = "Eisenholzkeule",
  },
  da = {
    ["Restore my mana"] = "Genopret min mana",
    ["Ironwood Club"] = "Jerntræskølle",
  },
}

return function(text)
  local own = texts[i18n.language_code()]
  return own and own[text] or i18n.translate(text)
end
```

Each language table maps English strings to translations. The returned function checks the mod's translations
for the player's language, then calls `i18n.translate` for any missing strings. That reuses game translations
such as "Club" where available. Otherwise the English text appears.

The languages go by their code: `be`, `bg`, `cs`, `da`, `de`, `el`, `es`, `et`, `fi`, `fr`, `he`, `hr`, `hu`, `it`,
`ja`, `ko`, `pl`, `pt_BR`, `ro`, `ru`, `sv`, `tr`, `uk`, `zh_CN` and `zh_TW`. Save the file as UTF-8, or letters like ü
come out wrong.

## Using them

Load the function in `init.lua` and put it around every text the player sees:

```lua
local towners = require("devilutionx.towners")
local player = require("devilutionx.player")
local tr = require("mods.mymod.texts")

towners.addDialogOption("cain",
  function()
    return tr("Restore my mana")
  end,
  function()
    player.self():restoreFullMana()
  end
)
```

For a text with a number in it, translate first and fill in the number after:
`string.format(tr("Bring me %d clubs"), 5)`.

The names of [items](../data/items.md#adding-an-item) and [towns](creating-a-town.md) that you add from Lua work the same
way: `name = tr("Ironwood Club")`.

## Names in a table

Monsters, and items that you [add from a table](../data/items.md#from-a-table), have their names in a TSV file. Make a
copy of it for each language, change only the names, and pick the one to load:

```lua
local events = require("devilutionx.events")
local i18n = require("devilutionx.i18n")
local monsters = require("devilutionx.monsters")

local translated = {
  de = "txtdata\\monsters\\mymonsters_de.tsv",
}

events.MonsterDataLoaded.add(function()
  monsters.addMonsterDataFromTsv(translated[i18n.language_code()] or "txtdata\\monsters\\mymonsters.tsv")
end)
```

When you change the numbers in one of the files, change them in all of them.

## What can't be translated

Texts that you change in the tables of the game, such as [speeches](../../reference/data-tables.md#texts), quest names,
prefixes and suffixes, are shown as you wrote them in every language. The game looks up its translations by the English
text, and has none for a new one. For the same reason, leave the texts you don't need to change exactly as they are.

!!! warning "Don't put a `.mo` file in a mod"
    The game keeps its translations in files like `de.gmo`. One in a mod isn't read when the game starts, as the
    language is loaded before the mods. It is when the player picks the language in the settings, but then it replaces
    all texts of the game, not only yours.

## Trying it

Pick the language in Settings > Language, then restart the game. Names of items and monsters are only read at the start,
so without it they stay in the language from before.

Use the words the game uses. They are in the `.po` files in
[Translations](https://github.com/diasurgical/devilutionX/tree/master/Translations), which
[Poedit](https://poedit.net/) opens. To improve the translation of the game itself or add a language, see DevilutionX's
[Translation Guide](https://github.com/diasurgical/devilutionX/wiki/Translation-Guide).
