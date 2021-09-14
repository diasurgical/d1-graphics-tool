## TODO

### Add
- Display hovered index and selection length in the informationLabel
    - Index: x, Selection length: y
- Implement backup files (.bak) when editing PAL/TRN
    - A copy of the PAL/TRN file is created automatically (e.g. redv.trn.bak)
        - Only if it does not exist and only when saving
    - Add associated setting in the settings dialog
- Add export options for level tiles to be compatible with Tiled
    - Special tiles must be merged into the spritesheet (for the right tiles)
    - Adjust line/column number
- Add export options for monsters compatible with Tiled
- Add AppImage build for Linux (and .msi for Windows?) to CI.
- Add CEL/CL2/PAL/TRN mappings in a JSON file for diablo and hellfire (retail version).
- Implement shadow selection when picking translation.
