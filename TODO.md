## TODO

### Merge modding-tools into this repository

The Tiled level editing kit in [modding-tools](https://github.com/diasurgical/modding-tools) depends on this tool for
its tilesets, so the two should live and be released together. This repository keeps its history and gains the kit.

- Afterwards: move the open modding-tools issues over, archive modding-tools and point its README to the docs.

### Guides for a full mod

What the docs still lack to make a whole mod. Add each guide to the nav in `zensical.toml`, and its example to the
[demo mod](demo-mod/README.md).

#### Text and quests

- Speeches: changing and adding them in `textdat.tsv`, using them as gossip and for quests (`quest_dialog.tsv`), and
  replacing the voice lines. The example speech has no voice.
    - Blocked by a fix in DevilutionX: with `None` as the sound of a speech, `PlaySFX` and `GetSFXLength` read outside the
      sound table. They should return early, the text then scrolls at the speed for speeches without sound.

### Fixes in DevilutionX

- Crash after naming a new hero when only one class is in the menu. `SelheroNameSelect` calls `SelheroLoadSelect(1)`,
  which reads the second entry of `vecSelHeroDlgItems`, and that list then only holds the one class.
    - Afterwards: remove the advice to leave at least two classes in the menu from the guide on
      [classes and spells](docs/guides/data/classes-and-spells.md).
- Distorted frames for a new class with the graphics of the warrior. `SetPlrAnims` only lowers the idle frames with a bow
  to 8, and the death frames in medium and heavy armor to 15, for `HeroClass::Warrior` and `HeroClass::Barbarian`.
    - Afterwards: set `idleFrames` back to 10 and `deathFrames` to 20 in `animations.tsv` of the Templar in the demo mod,
      and remove the step about it from the guide on [classes and spells](docs/guides/data/classes-and-spells.md).
