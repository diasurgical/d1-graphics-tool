# Changelog
All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## 1.2.0 - 2026-12-17
### Added
- Export to GIF, including animated sprites
- Support for importing and exporting PCX images
- Support for opening and saving PCX files, including fonts and their glyph widths
- Command line conversion between sprites (CEL/CL2/CLX) and images
- Importing sprite sheets
- Conversion of tile sheets to tilesets, including updating the open tileset
- Command line conversion of tile sheets to tilesets with a palette made from the sheet
- Importing and exporting palettes as 16x16 images
- Adjusting the hue, saturation and brightness of palette colors, and evening out their ramps
- Export of tilesets for Tiled, including arches and tree tops
- Tiled level editing kit, previously diasurgical/modding-tools
- Blender template for rendering monsters, items and tilesets, with sample models
- Export of every tileset of the Tiled kit at once, including monsters and objects, along with the game's DUN files, also for mods
- Export of all graphics of a game folder or MPQ at once
- Opening graphics directly from MPQ archives, loaded together with mods in the order of the game
- Default zoom setting
- Configurable background color
- Monster variant selector for CL2/CLX, with automatic TRN loading
- Automatic palette and translation selection for Diablo and Hellfire files, also for the files of mods
- Support for custom game data for mods (`--game-data`)
- Display color index and selection length when hovering palettes and translations
- Lighting preview for tilesets
- Selection preview when picking translation colors
- Adding new frame groups to sprites
- Resizing all frames of a sprite
- Applying translations to the colors of a sprite
- Guide to restoring the original menu fonts in DevilutionX
- Command line conversion of videos and rendered frames to Smacker videos (SMK)
- Packing mods into MPQs, compressed for DevilutionX or uncompressed, also from the command line
- Guides to editing and creating levels with Tiled
- Guides to the main window, opening MPQs, opening files, exporting and setting up a mod
- Guides to how tilesets work and creating a tileset
- Guides to importing a font and creating a load screen and a main menu
- Guides to palettes, color cycling and TRN files
- Guides to creating and editing sprites, items and heroes, sprite shadows, townspeople, Lua mods, small tasks and translating a mod
- Guides to monster sounds, replacing the music and replacing the intro
- Guides to changing and adding monsters, items, classes, spells and quests
- Overview of what a mod can and can't change
- Demo mod with an example of nearly everything in the guides, its source files and a guide that goes through it
- Guides to matching the camera and light of the game in 3D renders and rendering monsters, items, objects, tilesets and load screens
- Reference of DevilutionX's Lua API and data tables
- Reference of the game's file formats
- Diablo Modding Kit documentation website with modding guides and a D1GT manual
- AppImage for Linux and MSI installer for Windows
- macOS builds

### Changed
- Smaller CLX files
- Split "Deduplicate Tileset" into "Deduplicate Frames" and "Deduplicate Tiles"
- Renamed the "Palette" menu to "Color"
- Consistent naming of tiles and megatiles

### Fixed
- Palette cycling had no effect during sprite and tileset playback
- Incorrect color cycling in Hell and the Crypt
- Swapped Crypt (L5) and Nest (L6) labels in the tileset view
- Undo staying disabled after editing colors
- Corrupted level CEL files when saving complex transparent frames
- Incorrect CEL header for frames taller than 160 pixels
- Saving CL2 files on big-endian systems
- Reading past the end of truncated CEL/CL2 files
- Garbled bow attacks of the warrior
- Base monster TRNs not displayed as in game
- Pink and purple pixels of added frames turning into the magenta of the default palette
- Wrong frames assigned to sub-tiles when replacing a tile
- Imported fonts added to the open sprite when keeping its unsaved changes
- Wrong characters when importing a font's symbols above U+09FF
- Sub-tile properties reset when replacing a sub-tile
- Wrong frame encoding for frames of inserted or appended sub-tiles and tiles
- Images one frame wide or high added to a tileset as a single frame
- Error message when dropping a frame or sub-tile image on a tileset
- Automap properties lost or shifted after inserting or appending tiles from images
- Freeze when entering a very large sub-tile height
- Command line crash when exporting a tileset that refers to missing frames
- Saving or closing a palette/translation affecting another file with the same name
- Misspelled "Save Translation As..." menu item
- Cut-off content types in the Export dialog
- Unreadable read-only fields with a dark theme
- Windows: Menus opening on the wrong monitor

## 1.1.0 - 2024-12-14
### Fixed
- Incorrect CLX header
- Crash when trying to fetch invalid offset

### Changed
- Rename "Add <x>" to "Append <X>"
- Improve color selector

### Added
- Support for empty sprite frames
- Support for importing symbols from fonts as a spritesheet
- Display mouse cordinates
- More actions can now be undon/redon

## 1.0.1 - 2023-11-09
### Fixed
- Windows: No longer requires MSVC installation to run.
- Linux: Now depends on the correct version of Qt.
- Linux: Settings are now saved correctly, and recent paths are remembered.
- Frame counter no longer resets when only one frame exists.
- Corrected the issue of the wrong frame being displayed in tile mode.

### Changed
- Aligned the tileset naming convention with other projects.

### Added
- Introduced an alert for users when an image doesn't fit in the tileset.
- Users can now drag the view using the middle mouse button.

## 1.0.0 - 2023-04-12
### Added
- Create new sprites or tilesets.
- Ability to save graphics in Diablo 1 formats.
- Ability to add, insert, delete and replace frames.
- Ability to modify the tiles and subtiles.
- Ability to create, add, insert, delete or replace tiles and subtiles.
- Ability to optimize tilesets.
- View and edit tilset properties
- Subtile height is now editable.
- Export to any image format supported by Qt (JPEG, WEBP, etc.).
- Option to limit the range of exported items.
- Context menu to undo/redo modifications of the palette/translation.
- Drag and drop support.
- Recent files list.
- Icon buttons to create, load, and save palette/translation in place.
- Open As menu option to open bugged files.
  (use width 96 to open wlbat.cl2, whbat.cl2 and wmbat.cl2 graphics of the warrior)
- File dialogs start from the last used folder/file (even after restart).
- Configurable playback speed.
- Palette cycling animation of Diablo 1 and Hellfire.
- Button to apply trn-adjustments of the game (done to normal monster-trns).

### Fixed
- Memory leaks.
- A bunch of bug fixes.

## 0.5.0 - 2021-08-12
### Added
- Color palette (PAL) write support.
- Color translation (TRN) write support.
- Multi-selection support in the palette widgets.
- Color editing in the palette widget.
- Translation editing in the palette widgets.
- Undo/redo support for color palette and color translation editing.
- "Show translated colors" display filter for color translations palette widgets.
- CEL level tiles can now be clicked to select the corresponding sub-tile.
- CEL level sub-tiles can now be clicked to select the corresponding frame.
- CEL/CL2 frames can now be clicked to select the corresponding color in the palette widgets.
- Cycling through tiles, sub-tiles, frame groups and frames is now allowed when clicking previous/next on first/last item.
- New setting for palette default color.
- New setting for selection border color.
- Tooltip to display full path of PAL/TRN files when hovering the path dropdown list.
- Application icon.

### Changed
- Qt Framework updated to 6.1.2.
- Palette view is replaced by three palette widgets (one for the palette and two for translations).
- Palette hits are now displayed in the same graphic view as colors through a display mask mechanism.
- Translation 1 and 2 have been swapped and renamed "Translation" and "Unique translation"; unique translation applies first.

### Removed
- town.pal (_town.pal) from the application resource file.

### Fixed
- CEL/CL2 group and frame button alignments.
- Level CEL tile, sub-tile and frame button alignments.

## 0.4.1 - 2021-03-11
### Changed
- Qt Framework updated to 5.15.2 LTS.

### Fixed
- CL2 loading issue, the top pixel line of CL2 frames was not loaded nor rendered.


## 0.4.0 - 2020-01-08
### Added
- Palette hits view for all frames and current frame.
- Palette translation hits view for all frames and current frame.
- Palette hits view for current tile and current sub-tile when displaying a level CEL.
- JSON configuration file and corresponding settings dialog.
- Working folder setting.
- Status bar message when opening file.

### Changed
- Default palette from town.pal to builtin _default.pal.
- Default palette translation to _null.trn.

### Fixed
- Export dialog button height.

## 0.3.2 - 2020-01-08
### Changed
- Qt Framework updated to 5.12.6 LTS.
- Rewrite changelog.

### Fixed
- Fix palette display bug (unexpected crop).

## 0.3.1 - 2018-03-09
### Changed
- Qt Framework updated to 5.9 LTS.
- Code cleaning.

## 0.3.0
### Added
- Automatic TRN listing.
- BMP and PNG export support (multi-file or sprites).

### Changed
- Cleaned CelFrameBase constructor.
- Optimized TIL QImage rendering by adding and using tile width and pixel width/height.

### Fixed
- Bug fix for Type 2, 3, 4, 5 frames rendering.
- Bug fix for automatic PAL loading.
- Bug fix for mono-group CEL/CL2 files.

## 0.2.4
### Added
- Zoom support.
- CEL/CL2 group based playing support.
- Incomplete export support (only GUI).

## 0.2.3
### Added
- MIN and TIL viewing support for level CEL files.

### Fixed
- Bug fix for Type 2 and 3 frames detection.

## 0.2.2
### Added
- Double TRN support.
- Automatic PAL listing/loading.

## 0.2.1
### Added
- Full CL2 viewing support.

## 0.2.0
### Added
- Full CEL viewing support (including level CEL files).

### Changed
- Object model modified so D1Cel and D1Cl2 classes both inherit D1CelBase.
- CelView modified to allow CEL compilations and CL2 groups browsing.

## 0.1.3
### Added
- Incomplete CEL viewing support , new algorithm, only level CEL files are not displayed.

## 0.1.2
### Added
- Full TRN viewing support.

## 0.1.1
### Added
- Incomplete CEL viewing support, new algorithm, only level CEL files are not displayed.

## 0.1.0
### Added
- Full PAL viewing support.
- Incomplete CEL viewing support.
