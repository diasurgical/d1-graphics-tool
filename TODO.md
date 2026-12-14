## TODO

### Merge modding-tools into this repository

The Tiled level editing kit in [modding-tools](https://github.com/diasurgical/modding-tools) depends on this tool for
its tilesets, so the two should live and be released together. This repository keeps its history and gains the kit.

- Afterwards: move the open modding-tools issues over, archive modding-tools and point its README to the docs.

### Bugs and rough edges

- Palette cycling during playback does nothing: `MainWindow::nextPaletteCycle` has its body commented out, so the
  Caves/Hell/Crypt/Nest options of the sprite view have no effect and Play does nothing in the tileset view. The
  tileset view also lists "Nest (L5)" and "Crypt (L6)" where the sprite view has them the right way round (the crypt
  is L5). Update the Main Window guide once it works.
- Files opened from `hellfire.mpq` don't find the palettes in `DIABDAT.MPQ` (e.g. the Hellfire town shows with the
  built-in palette), because each MPQ is extracted on its own. Use the `DIABDAT.MPQ` next to it, as Export Tiled
  Tilesets does, then drop the workaround from the Opening an MPQ guide.
- The warrior's bow attacks (`plrgfx/warrior/w?b/w?bat.cl2`) have a clipping header for 128-wide frames while the
  frames are 96 wide, so Open, the export and the command line decode them garbled. Known widths in the game data
  would fix them, then update the Opening Files guide.
- The palette hits of a tileset say "tile" and "sub-tile" while the view says "MegaTiles" and "Tiles".

### Documentation

The docs should grow a set of task guides, written one at a time, each with screenshots. Add each to the nav under its
group (Getting Started, or Guides grouped as Tilesets, Sprites, Fonts and UI, Palettes, Levels, 3D Rendering).

#### Getting started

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

#### 3D Rendering

- Rendering animations in 8 directions: the `modeling/template.blend` camera and lighting, setting the output path,
  selecting the rig and running `modeling/render-sprite.py`, the output folder per direction, then building the CL2 in
  D1GT (import the frames, Regroup, save) and the monster data that goes with it (`modeling/README.md`).
- Creating an object from a 3D model: rendering it with the template camera and lighting, single frame vs animated
  (e.g. a chest opening), fitting the palette, saving it as a CEL and hooking it up in the game data.
- Creating a tileset from 3D models: rendering floor and wall pieces at the isometric angle onto the megatile grid,
  splitting the render into a megatile sheet, then Tileset > Import from a sheet and setting the tileset properties.
