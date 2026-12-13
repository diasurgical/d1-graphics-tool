## TODO

### Merge modding-tools into this repository

The Tiled level editing kit in [modding-tools](https://github.com/diasurgical/modding-tools) depends on this tool for
its tilesets, so the two should live and be released together. This repository keeps its history and gains the kit.

- [ ] Import the history: on a clone of modding-tools, `git filter-repo --to-subdirectory-filter tiled/` (dropping
      `Tiled/tilesets/monsters.png` and `objects.png`, which are game art the tool now generates), then merge it here
      with `--allow-unrelated-histories`.
- [ ] Layout: `tiled/` holds `extensions/`, `rules/`, `stamps/`, `tilesets/*.tsx`, `diablo.tiled-project` and
      `example.tmx`. `Tiled/docs/images/` moves to `docs/assets/images/tiled/`.
- [ ] Rewrite `Tiled/README.md` as a guide in `docs/guides/` that uses Open MPQ and the Tiled exports of this tool
      instead of Ladik's MPQ Editor and manual exports, with screenshots.
- [ ] GUI action that writes every tileset the kit needs (the 7 level sheets, monsters and objects) into a chosen Tiled
      project folder in one go, so setting up is: download the kit, pick the MPQ, pick the folder.
- [ ] Consider generating `monsters.tsx` and `objects.tsx` along with their PNGs instead of keeping them in the
      repository, so they always match the game data.
- [ ] Release: a job in `release.yml` that zips `tiled/` (no game art) into a kit, e.g. `D1GraphicsTool-Tiled-Kit.zip`,
      attached to the same draft release.
- [ ] CI: path filters so changes only under `tiled/` or `docs/` don't run the C++ builds.
- [ ] Afterwards: move the open modding-tools issues over, archive modding-tools and point its README to the docs.
