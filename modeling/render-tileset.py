import bpy
import os
import shutil
import numpy as np

# This Blender script renders the megatiles of a tileset and cuts them in to a sheet for D1GT
#
# How to use:
# 1: Give each megatile a frame on the timeline, frame 1 is megatile 1
# 2: Sort the objects in to collections:
#    Floor      the ground, it may be larger than the megatile
#    Rock       the solid ground around the rooms, just below the top of the walls
#    Arches     what the player can walk under, the parts over the left and right subtile become special frames
#    Neighbors  the walls that continue in the megatiles behind this one, only their foot is used
#    Doors      the leaves of doors, which are part of the megatile and also become the sprite of the door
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
#   doors.png    the doors side by side, for File > Import > Sprite Sheet

scene = bpy.context.scene
output = bpy.path.abspath(scene.render.filepath)
COLUMNS = 4
# how far above the floor the game's tiles have their part of the rock, in pixels
RAISED = 64
# The special frames are numbered as they are found, except for the ones the game expects at a fixed number. In the
# cathedral those are two broken arches and the open doors
SPECIAL_FRAMES = {('left', 121): 4, ('left', 123): 5, ('left', 175): 7, ('right', 176): 8}
# Arches in the shadow of another one, the game uses the frame of the one without a shadow for them
SHADED_ARCHES = {('left', 147): ('left', 11), ('right', 149): ('right', 12), ('right', 153): ('right', 12)}
# where the subtiles are in the render, from the left and above the bottom
SUBTILES = {'top': (32, 32), 'right': (64, 16), 'left': (0, 16), 'bottom': (32, 0)}


def objects(name):
    collection = bpy.data.collections.get(name)
    return set(collection.all_objects) if collection else set()


def render(path, hidden=(), holdout=()):
    """
    Render the current frame, the hidden objects still cast their shadow and the holdout ones also cover what is behind
    them. Row 0 of the result is the bottom one
    """
    visible = [obj for obj in hidden if obj.visible_camera]
    for obj in visible:
        obj.visible_camera = False
    for obj in holdout:
        obj.is_holdout = True
    scene.render.filepath = path
    try:
        bpy.ops.render.render(write_still=True)
    finally:
        for obj in visible:
            obj.visible_camera = True
        for obj in holdout:
            obj.is_holdout = False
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


def placement():
    """Where everything is at the current frame, megatiles where this is the same look the same"""
    return tuple((obj.name, obj.hide_render, *(round(value, 4) for row in obj.matrix_world for value in row))
                 for obj in scene.objects)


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
    rock, doors = objects('Rock'), objects('Doors')
    numbers = range(scene.frame_start, scene.frame_end + 1)
    rows = -(-len(numbers) // COLUMNS)
    sheet = np.zeros((rows * height, COLUMNS * 256, 4), dtype=np.float32)
    subtiles, specials, leaves = [], [], []
    frames = {}  # the special frames by number
    places = {}  # the special frame of each side of the megatiles
    door_uses = []
    done = {}  # the passes of the megatiles that are rendered, by the placement of the blocks
    temporary = os.path.join(output, 'pass.png')
    for index, number in enumerate(numbers):
        scene.frame_set(number)
        path = os.path.join(folder, f'{number:03}.png')
        key = placement()
        if key in done:
            first, passes = done[key]
            shutil.copyfile(first, path)
        else:
            # the floor and the foot of the walls, and what stands on it
            whole = render(path)
            upright = render(temporary, floor | rock | neighbors)
            low, high = whole, upright
            special = render(temporary, others) if arches else np.zeros_like(whole)
            if special.any():
                low = render(temporary, arches)
                high = render(temporary, floor | rock | neighbors | arches)
            on_rock = bool(rock) and render(temporary, set(scene.objects) - rock).any()
            if on_rock:
                # the rock covers the wall up to its top, also above the part that belongs to this megatile
                upright, high = whole * (upright[..., 3:] > 0), low * (high[..., 3:] > 0)
            # a door is drawn over the megatile, so it only has what isn't behind the wall
            door = np.zeros_like(whole)
            if doors and render(temporary, set(scene.objects) - doors).any():
                door = render(temporary, holdout=set(scene.objects) - doors)
            passes = whole, upright, low, high, special, on_rock, door
            done[key] = path, passes
        whole, upright, low, high, special, on_rock, door = passes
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
            cut = np.s_[y:y + height, x:x + 64]
            part = special[cut] * (above[name] | ground)[..., None]
            if part[..., 3].any():
                part = reuse(part, specials)
                place = (name, number)
                frame = SPECIAL_FRAMES.get(place) or places.get(SHADED_ARCHES.get(place))
                if not frame:
                    frame = next((known for known, pixels in frames.items() if pixels is part), None)
                if not frame:
                    frame = next(free for free in range(1, 1000)
                                 if free not in frames and free not in SPECIAL_FRAMES.values())
                frames.setdefault(frame, part)
                places[place] = frame
            if door[cut][..., 3].any():
                part = reuse(door[cut], leaves)
                frame = [known is part for known in leaves].index(True)
                if frame == len(door_uses):
                    door_uses.append([])
                door_uses[frame].append(f'{name} of {number}')
    save(os.path.join(output, 'sheet.png'), sheet)
    print(f'sheet.png: {len(numbers)} megatiles')
    if frames:
        empty = np.zeros((height, 64, 4), dtype=np.float32)
        count = max(frames)
        save(os.path.join(output, 'specials.png'),
             np.concatenate([frames.get(frame, empty) for frame in range(1, count + 1)], axis=1))
        print(f'specials.png: {count} frames')
        for frame in sorted(frames):
            used = [f'{name} of {number}' for (name, number), other in places.items() if other == frame]
            print(f'specials.png frame {frame}: {", ".join(used)}')
    if leaves:
        save(os.path.join(output, 'doors.png'), np.concatenate(leaves, axis=1))
        print(f'doors.png: {len(leaves)} frames')
        for frame, used in enumerate(door_uses, 1):
            print(f'doors.png frame {frame}: {", ".join(used)}')
    if os.path.exists(temporary):
        os.remove(temporary)


current_frame = scene.frame_current
filepath = scene.render.filepath
try:
    main()
finally:
    scene.render.filepath = filepath
    scene.frame_set(current_frame)
