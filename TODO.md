## TODO

### Change
- Remove CelView and LevelCelView dependencies from PaletteWidget by leveraging signals/slots.
- CLX writer: carry solid pixel runs across line ends like DevilutionX's `Cl2ToClx` does (saves ~1 byte per line on mostly-opaque frames).
- CLX writer: don't split transparent runs at 32-line block boundaries, only CL2 needs that (`d1cl2.cpp` `writeFrameData`).

### Upstream (DevilutionX)
- `ClxApplyTrans` (`clx_render.cpp`) stores the `uint32_t` pixel data size in a `uint16_t remaining`, so frames with more than 64 KiB of pixel data get only partially translated, or the loop can run past the end of the sprite.
