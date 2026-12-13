## TODO

### Merge modding-tools into this repository

The Tiled level editing kit in [modding-tools](https://github.com/diasurgical/modding-tools) depends on this tool for
its tilesets, so the two should live and be released together. This repository keeps its history and gains the kit.

- Afterwards: move the open modding-tools issues over, archive modding-tools and point its README to the docs.

### Documentation

The docs should grow a set of task guides, written one at a time, each with screenshots. Add each to the nav under its
group (Getting Started, or Guides grouped as Tilesets, Sprites, Fonts and UI, Palettes, Levels).

#### Getting started

- Tour of the main window: frame/group/tile navigation, zoom, animation playback, the palette widget, palette hits,
  undo history, settings.
- Opening an MPQ: browsing, opening files from it, read-only so Save As to a folder, Hellfire next to DIABDAT.
- Opening files: what Open picks automatically and when to use Open As (tileset with MIN/TIL/SOL/AMP, clipped,
  frame widths for headerless files).
- Exporting: frames, sheets, GIF, flat vs 2.5D megatiles, special frames; Tools > Export All Graphics.
- Expand `getting-started/mod-setup.md`: making the game data JSON for a mod step by step (palettes, monsters,
  specials, Tiled tiles), exporting the Tiled tilesets of the modded game, where the files go so DevilutionX loads
  them.

#### Tilesets

- What a tileset is: frames (CEL) → subtiles (MIN) → tiles/megatiles (TIL), plus SOL and AMP, and the special frames
  CEL.
- Creating a tileset step by step: drawing the megatiles, Tileset > Import from a sheet, picking the palette, subtile
  height, saving all files.
- Editing a tileset: replacing frames, building subtiles from frames, tiles from subtiles, clone/insert/delete, the
  Cleanup/Deduplicate/Sort tools, Usage Report, and why tile numbers must stay put (game logic and DUN files).
- Tileset properties: subtile flags (solid, block light, block missile, transparent, allow trap, left/right masked),
  automap type and flags, frame encoding (square, triangles, trapezoids) and how the game uses each.
- Updating a tileset from a sheet: export a flat megatile sheet, edit it, Tileset > Update from Sheet (keeps numbers and
  properties), the same on the command line with `--til`.
- Special frames: arches and tree tops, the special map, drawing them in exports.

#### Sprites

- Creating a sprite: monster, NPC/towner, object, missile, with groups per direction (8 or 16) and the animation
  letters a monster needs (n, w, a, h, d, s); from a folder of frames or a sheet, in the GUI and the CLI; CL2 vs CLX.
- Editing a sprite: insert, append, replace and delete frames and groups, Regroup, Resize Frames, Optimize Frames,
  clipping header.
- Items and player graphics: `objcurs.cel` (cursor/inventory), item drop animations, the many `plrgfx` files per class,
  armour and weapon.

#### Fonts and UI

- Importing a font: Import > Font, symbol ranges, render settings, `NN-XX.clx` naming and the glyph width file; link
  `guides/fonts/restoring-original-fonts.md` as a worked example.
- Creating a load screen: the size the game expects, picking/making its palette, saving as PCX/CEL/CLX, the progress
  bar.

#### Palettes

- The palette: 256 colours, the lower 128 belong to the level (or town/load screen) and change with it, the upper 128 are
  shared by items, players, monsters and the UI so they stay right everywhere; light shading in 16-colour ramps;
  default palette colour; picking colours that survive palette switches.
- Colour cycling: which levels cycle which ranges (lava/water in caves, hell, crypt, nest), previewing it, keeping
  cycling colours out of art that shouldn't animate.
- Working with TRN files: what a translation is, the monster colour variants and unique monster TRNs, the Variant
  selector and game data, creating and editing a TRN, Apply Translation to bake it in.
