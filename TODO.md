## TODO

### Merge modding-tools into this repository

The Tiled level editing kit in [modding-tools](https://github.com/diasurgical/modding-tools) depends on this tool for
its tilesets, so the two should live and be released together. This repository keeps its history and gains the kit.

- Rewrite `tiled/README.md` as a guide in `docs/guides/` that uses Open MPQ and the Tiled exports of this tool
  instead of Ladik's MPQ Editor and manual exports, with screenshots.
- GUI action that writes every tileset the kit needs (the 7 level sheets, monsters and objects) into a chosen Tiled
  project folder in one go, so setting up is: download the kit, pick the MPQ, pick the folder.
- Consider generating `monsters.tsx` and `objects.tsx` instead of keeping them in the repository, so they always
  match the game data (their PNGs are already left to the export).
- Release: a job in `release.yml` that zips `tiled/` (no game art) into a kit, e.g. `D1GraphicsTool-Tiled-Kit.zip`,
  attached to the same draft release.
- CI: path filters so changes only under `tiled/` or `docs/` don't run the C++ builds.
- Afterwards: move the open modding-tools issues over, archive modding-tools and point its README to the docs.
