## TODO

### Add
- Add settings
    - Background color? (grey, green, magenta, cyan?)
    - Default zoom level (depending on CEL/CL2 type?)
        - By default: x2
        - Automatic dezoom when opening a bigger image?

### Change
- Offer known TRN variants when opening a CL2 (low priority, additive only; manual TRN loading stays as-is).
    - Purpose: quickly check an edited base sprite (e.g. `bat.cl2`) against every recolor that shares its palette indices.
    - Cheap version: dropdown of the `.trn` files in the same folder as the opened CL2.
    - Full version: read DevilutionX's `monstdat.tsv` (`assetsSuffix` -> `trnFile`) and `unique_monstdat.tsv` (`trn`, stacked on the base TRN) from a user-configured data folder instead of bundling the tables, so mods work and nothing goes stale. Unique monsters fill both the base and unique TRN slots.
- Remove CelView and LevelCelView dependencies from PaletteWidget by leveraging signals/slots.

### Fix
- Last color of PAL/TRN not displayed as transparent??
