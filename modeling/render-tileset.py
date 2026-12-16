import bpy
import os
import numpy as np

# This Blender script renders the megatiles of a tileset and cuts them in to a sheet for D1GT
#
# How to use:
# 1: Give each megatile a frame on the timeline, frame 1 is megatile 1
# 2: Sort the objects in to collections:
#    Floor      the ground, it may be larger than the megatile
#    Rock       the solid ground around the rooms, like the floor but raised by 64 pixels
#    Arches     what the player can walk under, the parts over the left and right subtile become special frames
#    Neighbors  the walls that continue in the megatiles behind this one, only their foot is used
#    Everything else is part of the megatile itself
# 3: Configure the render Output path, and the height in the resolution: 192 for megatiles of 160 pixels, 288 for 256
# 4: Press play in the script editor
#
# It can also be run without opening Blender:
#   blender -b tileset.blend -o /output/folder/ -P render-tileset.py
#
# The output folder gets:
#   megatiles/   the render of each megatile, to look at
#   sheet.png    the flat megatiles, 4 per row, for File > Import > Tileset Sheet
#   specials.png the special frames side by side, for File > Import > Sprite Sheet. The subtiles they
#                belong to are listed in the output of the script

scene = bpy.context.scene
output = bpy.path.abspath(scene.render.filepath)
COLUMNS = 4
# the height of the rock above the floor in pixels
RAISED = 64
# where the subtiles are in the render, from the left and above the bottom
SUBTILES = {'top': (32, 32), 'right': (64, 16), 'left': (0, 16), 'bottom': (32, 0)}


def objects(name):
    collection = bpy.data.collections.get(name)
    return set(collection.all_objects) if collection else set()


def render(path, hidden=()):
    """Render the current frame, the hidden objects still cast their shadow. Row 0 of the result is the bottom one"""
    visible = [obj for obj in hidden if obj.visible_camera]
    for obj in visible:
        obj.visible_camera = False
    scene.render.filepath = path
    try:
        bpy.ops.render.render(write_still=True)
    finally:
        for obj in visible:
            obj.visible_camera = True
    image = bpy.data.images.load(path)
    image.colorspace_settings.name = 'Non-Color'
    pixels = np.empty(len(image.pixels), dtype=np.float32)
    image.pixels.foreach_get(pixels)
    pixels = pixels.reshape(image.size[1], image.size[0], 4)
    bpy.data.images.remove(image)
    # the game has no partial transparency
    pixels[..., 3] = pixels[..., 3] >= 0.5
    pixels[pixels[..., 3] == 0] = 0
    return pixels


def save(path, pixels):
    image = bpy.data.images.new('sheet', pixels.shape[1], pixels.shape[0], alpha=True)
    image.colorspace_settings.name = 'Non-Color'
    image.alpha_mode = 'STRAIGHT'
    image.pixels.foreach_set(pixels.astype(np.float32).ravel())
    image.filepath_raw = path
    image.file_format = 'PNG'
    image.save()
    bpy.data.images.remove(image)


def reuse(tile, known):
    """The known tile that looks the same, so tiny differences in the light don't turn it in to another one"""
    for other in known:
        if np.abs(other - tile).max() < 0.02:
            return other
    known.append(tile)
    return tile


def masks(height, raised=0):
    """The pixels of the floor of a subtile (4, 8 ... 64 ... 8, 4 wide), and those above it for each subtile"""
    ground = np.zeros((height, 64), dtype=bool)
    for y in range(31):
        half = 2 * (y + 1 if y < 16 else 31 - y)
        ground[raised + y, 32 - half:32 + half] = True
    above = {name: np.zeros((height, 64), dtype=bool) for name in SUBTILES}
    # the left and right subtile only have the half that isn't in front of the top one, the bottom one has nothing
    for name, columns in (('top', slice(0, 64)), ('left', slice(0, 32)), ('right', slice(32, 64))):
        above[name][raised + 16:, columns] = True
        above[name] &= ~ground
    return ground, above


def main():
    width, height = scene.render.resolution_x, scene.render.resolution_y
    if width != 128 or height % 32 or scene.render.resolution_percentage != 100:
        raise RuntimeError('The resolution has to be 128 by 192, or by 288 for tilesets with 8 rows of frames')
    height -= 32  # of a subtile
    folder = os.path.join(output, 'megatiles')
    os.makedirs(folder, exist_ok=True)
    floor, arches, neighbors = objects('Floor'), objects('Arches'), objects('Neighbors')
    others = set(scene.objects) - arches
    rock = objects('Rock')
    numbers = range(scene.frame_start, scene.frame_end + 1)
    rows = -(-len(numbers) // COLUMNS)
    sheet = np.zeros((rows * height, COLUMNS * 256, 4), dtype=np.float32)
    subtiles, specials = [], []
    uses = []  # where each of the special frames goes
    temporary = os.path.join(output, 'pass.png')
    for index, number in enumerate(numbers):
        scene.frame_set(number)
        # the floor and the foot of the walls, and what stands on it
        whole = render(os.path.join(folder, f'{number:03}.png'))
        upright = render(temporary, floor | rock | neighbors)
        low, high = whole, upright
        special = render(temporary, others) if arches else np.zeros_like(whole)
        if special.any():
            low = render(temporary, arches)
            high = render(temporary, floor | rock | neighbors | arches)
        on_rock = rock and render(temporary, set(scene.objects) - rock).any()
        ground, above = masks(height, RAISED if on_rock else 0)
        for column, (name, (x, y)) in enumerate(SUBTILES.items()):
            cut = np.s_[y:y + height, x:x + 64]
            side = name in ('left', 'right')
            tile = np.zeros((height, 64, 4), dtype=np.float32)
            tile[ground] = (low if side else whole)[cut][ground]
            tile[above[name]] = (high if side else upright)[cut][above[name]]
            bottom = (rows - 1 - index // COLUMNS) * height
            left = (index % COLUMNS) * 256 + column * 64
            sheet[bottom:bottom + height, left:left + 64] = reuse(tile, subtiles)
        for name in ('left', 'right'):
            x, y = SUBTILES[name]
            part = special[y:y + height, x:x + 64] * (above[name] | ground)[..., None]
            if not part[..., 3].any():
                continue
            part = reuse(part, specials)
            frame = [known is part for known in specials].index(True)
            if frame == len(uses):
                uses.append([])
            uses[frame].append(f'{name} of {number}')
    save(os.path.join(output, 'sheet.png'), sheet)
    print(f'sheet.png: {len(numbers)} megatiles')
    if specials:
        save(os.path.join(output, 'specials.png'), np.concatenate(specials, axis=1))
        for frame, places in enumerate(uses, 1):
            print(f'specials.png frame {frame}: {", ".join(places)}')
    if os.path.exists(temporary):
        os.remove(temporary)


current_frame = scene.frame_current
filepath = scene.render.filepath
try:
    main()
finally:
    scene.render.filepath = filepath
    scene.frame_set(current_frame)
