# Adding a Dialog Option to a Towner

When you talk to a towner, a menu of options opens: "Talk to Cain", "Identify an item", "Say goodbye". A Lua script
can add its own options to it, and decide each time the menu opens whether to show them. This guide adds two.

You need a mod with a script, see [First Steps with Lua](first-steps.md).

## Cain restores your mana

Cain offers to restore your mana, but only when it isn't full:

```lua
local towners = require("devilutionx.towners")
local player = require("devilutionx.player")
local audio = require("devilutionx.audio")

towners.addDialogOption("cain",
  function()
    local me = player.self()
    if me ~= nil and me.mana < me.maxMana then
      return "Restore my mana"
    end
    return nil
  end,
  function()
    local me = player.self()
    if me ~= nil then
      me:restoreFullMana()
      audio.playSfx(audio.SfxID.CastHealing)
    end
  end
)
```

Start a game, cast a spell, and talk to Cain: the option is above "Say goodbye".

![Cain's menu with "Restore my mana" above "Say goodbye", and the mana orb half empty](../../assets/images/lua/cain-option.png)

Choose it, and your mana is full again.

![The same spot after choosing the option: the mana orb is full](../../assets/images/lua/cain-after.png)

`towners.addDialogOption(towner, label, select)` takes:

- **The towner,** by its Lua name: `griswold`, `pepin`, `ogden`, `cain`, `farnham`, `adria`, `gillian` or `wirt`. These
    are the towners that have a menu. The wounded townsman, the cows and Hellfire's farmers have none, so options
    for them are never shown.
- **A function that returns the label.** The game calls it each time the menu opens. Return the text of the option to
    show it, or `nil` (or `""`) to leave it out this time.
- **A function that is called when the option is chosen.** The menu closes first.

`player.self()` is your own player, and `me.mana` and `me.maxMana` its mana in whole points. A method of the player
is called with `:`, as in `me:restoreFullMana()`.

## Pepin remembers the Butcher

Options can depend on the state of the game. This one only appears after the Butcher is dead, and the hero answers
out loud:

```lua
local towners = require("devilutionx.towners")
local player = require("devilutionx.player")
local game = require("devilutionx.game")
local message = require("devilutionx.message")

towners.addDialogOption("pepin",
  function()
    if game.isQuestDone(game.QuestID.BUTCHER) then
      return "The Butcher is dead"
    end
  end,
  function()
    message("Pepin: The townsman's soul can rest now. Thank you.")
    player.self():say(player.HeroSpeech.RestInPeaceMyFriend)
  end
)
```

A function that ends without `return` returns `nil`, so before the quest is done the option is hidden. The quests
are in `game.QuestID` by the names the game gives them: `BUTCHER`, `SKELKING`, `LTBANNER`, `ROCK`, `GARBUD`,
`ANVIL`, `BLIND`, `BLOOD`, `WARLORD`, `PWATER`, `SCHAMB`, `VEIL`, `ZHAR`, `MUSHROOM`, `BETRAYER`, `DIABLO`, and
Hellfire's `FARMER`, `GIRL`, `JERSEY`, `DEFILER`, `NAKRUL`, `CORNSTN`, `GRAVE`, `TRADER`.

## Good to know

- **Add options when the script runs,** not in an event. The game removes all of them when mods are reloaded, and the
    script adds them again.
- **Several options** for one towner are shown in the order they were added. A menu has room for a few more lines;
    options that don't fit are left out, with a warning in the log. A hidden option still takes up its line. Griswold's
    menu is already full, so he can't have any.
- **In multiplayer,** the functions run only on the computer of the player who talks to the towner. Changes to that
    player, like restoring mana, are seen by the others as the game sends them, but anything else stays on that
    computer.
- **In a town of your own,** the options belong to the role, not the place: an option for `cain` is shown by whoever
    has the storyteller's role, see [Creating a Town](creating-a-town.md).
