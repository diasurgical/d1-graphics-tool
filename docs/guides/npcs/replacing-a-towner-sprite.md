# Replacing a Towner's Sprite

This guide gives Griswold a new look: it takes his sprite out of the game, edits it, adds the shadow and puts it in a
mod. It works the same for every towner but the cows and the Complete Nut, see [How Towners Work](how-towners-work.md).

## 1. Get the frames

1. Load the game with File > Manage MPQs (see [Setting Up for Modding](../../getting-started/mod-setup.md)).
2. Open `towners/smith/smithn.cel` with File > Open from MPQ. It opens with `town.pal`.
3. Export the frames with File > Export: Format PNG, Type Frame, File(s) Multi. You get `smithn_cel_frame0000.png` to
    `smithn_cel_frame0015.png`, one for each of the 16 frames (see [Exporting](../../getting-started/exporting.md)).

On the command line:

```sh
D1GraphicsTool convert smithn.cel frames/
```

## 2. Edit them

Paint over the frames in any image editor, or render new ones, and keep:

- **The size.** Every frame is 96 × 96 pixels. Leave room on the left for the shadow.
- **The feet.** Keep them on the same row in every frame, where the original's are, so he doesn't float or sink.
- **The colors.** Use only the shared colors of the palette, 128 to 255, so he looks the same in any town (see
    [Colors](how-towners-work.md#colors)). Other colors are changed to the nearest shared one in step 4, so a smooth
    gradient can come out banded.
- **The background.** Keep it transparent.

If the outline stays the same, paint over the body, keep the shadow that is already there and skip step 3. If it
changes, or you draw new frames, leave the shadow out of every frame: the next step draws it.

## 3. Add the shadow

Run the script of [Fake Sprite Shadows](../sprites/shadows.md#adding-the-shadow) on the folder of new frames. Its
default settings are right for towners:

```sh
python add_shadow.py frames/ shadowed/
```

## 4. Make the CEL

Convert the frames back into a CEL, at the path of the original in your mod. Use the folder you edited, `frames/`,
if you skipped step 3:

```sh
D1GraphicsTool convert shadowed/ mymod/towners/smith/smithn.cel
```

Without `--palette`, only the shared colors are used. With `town.pal`, the tool would also pick from the town's own
colors. The frames are taken in the order of their names. In the tool, you can instead edit the frames of the open
`smithn.cel` in place with Edit > Frame > Replace, one frame at a time, and save it with File > Save As at
`mymod/towners/smith/smithn.cel`.

Open the new CEL in the tool and check it: the frames play in the right order, Show all frames hits uses nothing
between 1 and 127, and Sprite > Include Header is ticked, like the game's towner sprites.

## 5. Update the data

If the new sprite has 16 frames that do the same as the old ones, you are done: the game loads your
`towners/smith/smithn.cel` instead of its own.

If the number or the meaning of the frames changed, copy `towners.tsv` into your mod (see
[Moving a Towner](moving-a-towner.md#moving-him-in-tristram)) and in the row of `TOWN_SMITH`:

- set `animFrames` to the number of frames;
- write a new `animOrder` for them, or leave it empty to play them in order (see
    [Animation Order](animation-order.md));
- or, to keep the original next to yours, save yours under a new name, e.g. `mymod/towners/smith/smithnew.cel`,
    and set `animPath` to `towners\smith\smithnew`.

## 6. Try it

Enable the mod and enter the town. If Griswold is missing or the game stops when the town loads, check that the path
in `animPath` matches the file, and that every number of `animOrder` is less than `animFrames`.
