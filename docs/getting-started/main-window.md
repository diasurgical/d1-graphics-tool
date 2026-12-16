# The Main Window

The main window shows one graphic at a time: the frames on the left, and the palette and translations it is drawn with
on the right. What's in the left half depends on what you opened: a sprite (CEL, CL2, CLX or PCX) or a level tileset.
To open something, see [Opening an MPQ](opening-mpq.md) and [Opening Files](opening-files.md).

## Sprites

![The main window with a monster sprite open](../assets/images/main-window.png#only-light)
![The main window with a monster sprite open](../assets/images/main-window-dark.png#only-dark)

The name of the file is at the top, and the current frame below it. Under the frame:

- **Zoom:** `-` and `+` change the zoom, or type a factor in the field and press Enter. Large graphics open zoomed out
    so they fit, see [Settings](#settings).
- **Play** shows the frames of the current group one after the other, with the delay in milliseconds in the field next
    to it. Stop ends it. The dropdown next to it also cycles the colors of the palette as the caves, hell, the crypt
    or the nest do, see [Color Cycling](../guides/palettes/color-cycling.md).
- **Groups:** a sprite has one group of frames per direction (8 for monsters and players), or a single group, like
    objects, missiles and most towners. `|<`, `<`, `>` and `>|` go to the first, previous, next and last group, or
    type its number and press Enter. Changing the group goes to its first frame.
- **Frames:** the same for the frames. Frames are numbered through the whole file, so the frames of the second group
    of a monster with 15 frames per direction start at 16. The width and height of the current frame are on the right.

The status bar at the bottom shows the position of the pixel under the mouse. To move around a zoomed-in frame, drag
with the middle mouse button or use the scroll bars. Right-click the frame to insert, append, replace or delete
frames, also found in Edit > Frame.

## Tilesets

![The main window with the cathedral tileset open](../assets/images/getting-started/tileset.png#only-light)
![The main window with the cathedral tileset open](../assets/images/getting-started/tileset-dark.png#only-dark)

A [tileset](../reference/file-formats.md#tilesets) opens with all of its files, listed at the top. The tool calls the
subtiles of the MIN *tiles* and the tiles of the TIL *megatiles*. The view shows three images side by side: the
current frame, the current tile and the current megatile. Each has its own row of buttons under the zoom:

- **MegaTiles**, **Tiles** and **Frames** work like Frames for a sprite. `+` adds a new megatile or tile at the end,
    and the button next to it adds a copy of the current one. The size of the current megatile (in tiles), tile (in
    frames) and frame (in pixels) is on the right.
- Click a tile in the megatile to show that tile, and a frame in the tile to show that frame.
- **Play** cycles the colors of the palette as the level in the dropdown next to it does, see
    [Color Cycling](../guides/palettes/color-cycling.md).
- **Light** shows the tileset as dark as the game draws it at a light level, see
    [Lighting](../guides/palettes/the-palette.md#lighting).

Clicking a part also selects it for editing, shown as "Tile mode" or "MegaTile mode" above the view. While it's
shown, going to another frame puts that frame into the clicked spot of the tile, and going to another tile puts that
tile into the clicked spot of the megatile. Click the frame on the left to leave it before you browse. Undo doesn't
cover these changes, but they are only written when you save, so close the file without saving to discard them.

The tabs under the buttons hold the properties of the current megatile, tile and frame: the automap shape, the
collision and lighting flags and the frame encoding.

## Palette, translations and palette hits

Diablo's graphics store an index into a palette for each pixel, so the right half decides how they look. There are
three panels:

- **Palette**: the 256 colors the graphic is drawn with.
- **Translation**: a TRN that swaps colors before they are looked up in the palette, as the game does for the color
    variants of monsters.
- **Unique translation**: a second TRN applied on top, as the game does for unique monsters and effects like the
    stone curse.

Each panel lists the files it has loaded in the dropdown at the top left, so you can switch between them. When a file
is opened, the tool loads the palettes the game uses for it, see
[Opening Files](opening-files.md#palettes-and-translations). `_default.pal` and `_null.trn` are the built-in palette and the translation that changes nothing. The buttons at the
top create, open, save, save as and close a palette or translation, as does the Color menu, and you can drop PAL and
TRN files on a panel to load them.

Color > Export Palette as Image writes the palette as a 16×16 PNG, one pixel per color, and Color > Import Palette
from Image reads such an image back into the selected palette. This is a quick way to adjust colors in a paint program:
put the palette image next to a screenshot, adjust both together with the color tools of the paint program, cut the
16×16 square back out and import it. If the image also changed the colors from 128 up, which the items, monsters and
UI share on every level, the tool asks whether to keep the current ones. Undo reverts the import. The command line
takes such an image as a palette too.

Click a color to see its index and RGB value, or drag to select a range. Click a pixel of the frame to select its
color in all three panels. Double-click a color to select its whole [ramp](../guides/palettes/the-palette.md#lighting),
and keep the button down to drag over more ramps.

**Adjust...** in the Palette panel changes the hue, saturation and brightness of the selected colors. The panel and the
graphic show the result while you move the sliders, and you can still switch frames, zoom or change the light. **Even
steps to black** first fills each selected ramp from its brightest color, so it darkens evenly. Black stays black.
Selecting other colors applies the adjustment too, and Undo reverts the whole adjustment.

The dropdown at the top right of the Palette panel shows the **palette hits**: which colors the graphic uses. "Show
all frames hits" hides the colors that no frame uses, and "Show current frame hits" the ones the current frame
doesn't use. Tilesets also have "Show current MegaTile hits" and "Show current tile hits" for the current megatile and
tile. This shows which colors a graphic depends on, e.g. to check that it only uses colors that look
right in every palette it's drawn with. The translation panels have "Show translated colors" instead, which shows the
colors that the translation changes.

For a monster's CL2, the Variant dropdown above the panels lists the monsters that the game draws with this file, and
selecting one sets both translations to its colors.

## Undo

Edit > Undo (Ctrl+Z) and Edit > Redo undo and redo the changes to the frames (inserting, replacing and deleting them,
Sprite > Resize Frames and Apply Translation) and to the colors of the palettes and translations. Right-clicking a
palette panel offers them too. Changes to tiles, megatiles and their properties aren't part of it, and opening another
file clears it, so save before larger edits to a tileset.

## Settings

File > Settings:

![The Settings dialog](../assets/images/getting-started/settings.png#only-light)
![The Settings dialog](../assets/images/getting-started/settings-dark.png#only-dark)

| Setting | What it does |
|---------|--------------|
| Default palette color | The color that Clear gives the selected colors of a palette |
| Selection border color | The border around the selected colors |
| Background color | Drawn behind the frames, where they are transparent. Pick a color that the graphic doesn't use. |
| Default zoom | The zoom that graphics open with |
| Zoom out when opening graphics that don't fit | Opens large graphics, like load screens, at a zoom that fits the window |
| Game data | Which palettes, translations and monsters go with the files of the game: the built-in ones of Diablo or Hellfire, or a JSON file of your mod, see [Setting Up for Modding](mod-setup.md) |
| Mod packing | How Tools > Pack Mod to MPQ... compresses: as small as DevilutionX can read, or None for other MPQ tools |
| Monster variants | DevilutionX's monster data folder, used for the Variant dropdown instead of the game data |

The game data applies to the files opened after it is changed.
