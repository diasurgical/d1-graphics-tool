## TODO

### Add
- Read graphics directly from MPQ archives (DIABDAT.MPQ, hellfire.mpq, spawn.mpq, hfmonk/hfmusic/hfvoice), read-only.
    - https://github.com/diasurgical/mpqfs (MIT, C99, PKWARE built in). Vendor it or use a submodule, as fetching at build time breaks the offline Debian/Fedora builds.
    - mpqfs can not list files, use the listfiles of https://github.com/diasurgical/devilutionx-mpq-tools/tree/main/data (Unlicense), and the archive's own (listfile) if it has one (mods).
    - Loaders, tileset sibling lookup and game data palettes all work on paths, so extract what is needed to a temporary folder and reuse them.
    - CLI: accept an MPQ as input of `convert --all` (and --monsters/--objects).
    - GUI: "Open MPQ" with a tree of the archive, opening a file extracts its folder and the palettes/TRNs the game data lists for it.
