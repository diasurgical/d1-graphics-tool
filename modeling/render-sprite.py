import bpy
import os
from math import radians

# This Blender script renders the animations of a character from 8 angles for use as a monster in Diablo
#
# How to use:
# 1: Place the character at the center of the scene, facing the same way as Suzanne in the template
# 2: Configure the render Output path and resolution (the sprite size)
# 3: Give each action to render a Manual Frame Range, and a custom property "frames" with the number of
#    frames it has in the game. Turn on Cyclic Animation for the ones that repeat (standing and walking)
# 4: Press play in the script editor
#
# It can also be run without opening Blender:
#   blender -b monster.blend -o /output/folder/ -P render-sprite.py
#
# Each action gets a folder, with the images numbered by direction and frame: walk/a1-01.png
# Without any action that has "frames", the frame range of the scene is rendered to the output folder.
#
# The camera, sun and shadow floor are parented to the Turntable, which is rotated around the
# character, so nothing has to be selected and the character itself is never changed.
#
# Next create a new sprite in D1GT and append all images of a folder, regroup the frames in to
# 8 groups and save your sprite as .cl2

# The names of the actions to render, e.g. ['walk', 'attack'], or empty for all of them
only = []

scene = bpy.context.scene
turntable = bpy.data.objects['Turntable']
output = scene.render.filepath


def action_frames(action):
    """The points in time to render, spread evenly over the range of the action"""
    count = int(action['frames'])
    start, end = action.frame_range
    # the end of a loop is its start again, so it isn't rendered twice
    steps = count if action.use_cyclic else max(count - 1, 1)
    return [start + (end - start) * i / steps for i in range(count)]


def assign(obj, action, slot=None):
    obj.animation_data.action = action
    if slot:
        obj.animation_data.action_slot = slot
    elif action and not obj.animation_data.action_slot and obj.animation_data.action_suitable_slots:
        obj.animation_data.action_slot = obj.animation_data.action_suitable_slots[0]


def render(folder, frames):
    for direction in range(1, 9):
        # direction 1 faces the camera, the others follow clockwise
        turntable.rotation_euler.z = rotation + radians(45 * (direction - 2))
        for number, frame in enumerate(frames, 1):
            scene.frame_set(int(frame // 1), subframe=frame % 1)
            scene.render.filepath = os.path.join(output, folder, f'a{direction}-{number:02}.png')
            bpy.ops.render.render(write_still=True)


sprites = [action for action in bpy.data.actions if 'frames' in action]
# the character is whatever is using one of the actions now
characters = [(obj, obj.animation_data.action, obj.animation_data.action_slot) for obj in scene.objects
              if obj.animation_data and obj.animation_data.action in sprites]
if sprites and not characters:
    raise RuntimeError('Select one of the actions with "frames" for the character in the Action Editor')

rotation = turntable.rotation_euler.z
current_frame = scene.frame_current
try:
    for action in sprites:
        if only and action.name not in only:
            continue
        for obj, _, _ in characters:
            assign(obj, action)
        render(action.name, action_frames(action))
    if not sprites:
        render('', range(scene.frame_start, scene.frame_end + 1, scene.frame_step))
finally:
    for obj, action, slot in characters:
        assign(obj, action, slot)
    turntable.rotation_euler.z = rotation
    scene.render.filepath = output
    scene.frame_set(current_frame)
