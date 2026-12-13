## TODO

### Change
- Remove CelView and LevelCelView dependencies from PaletteWidget by leveraging signals/slots.
- CLX writer: carry solid pixel runs across line ends like DevilutionX's `Cl2ToClx` does (saves ~1 byte per line on mostly-opaque frames).
- CLX writer: don't split transparent runs at 32-line block boundaries, only CL2 needs that (`d1cl2.cpp` `writeFrameData`).

### Fix
- PCX writer: the even-width padding byte is RLE-encoded together with the line, so an odd-width line ending in color 0 merges the last pixel and the padding into one run. DevilutionX's `PcxToClx` decodes exactly `width` pixels and then skips one raw byte, so it overruns and desyncs the rest of the image. Encode `width` pixels, then the padding byte as its own literal.
- CEL writer: frames taller than 160px get a frame header larger than 10 bytes. DevilutionX (`CelToClx`) and our Auto-mode loader only recognize a header of exactly 10 bytes, so the header is read as pixel data. Always write a 10-byte header and only fill the first 5 block offsets (re-enable the commented-out guard in `writeFrameData`).

### Upstream (DevilutionX)
- `ClxApplyTrans` (`clx_render.cpp`) stores the `uint32_t` pixel data size in a `uint16_t remaining`, so frames with more than 64 KiB of pixel data get only partially translated, or the loop can run past the end of the sprite.
