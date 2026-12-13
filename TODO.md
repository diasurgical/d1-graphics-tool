## TODO

### Add
- Display hovered index and selection length in the informationLabel
    - Index: x, Selection length: y
- Implement backup files (.bak) when editing PAL/TRN
    - A copy of the PAL/TRN file is created automatically (e.g. redv.trn.bak)
        - Only if it does not exist and only when saving
    - Add setting to enable/disable the feature (enabled by default)
- Add AppImage build for Linux (and .msi for Windows?) to CI.
    - https://github.com/mapeditor/tiled/blob/master/.github/workflows/ubuntu-20.04.yml
    - https://github.com/mapeditor/tiled/blob/master/.github/workflows/packages.yml
- Add CEL/CL2/PAL/TRN mappings in a JSON file for diablo and hellfire (retail version).
- Implement shadow selection when picking translation.
