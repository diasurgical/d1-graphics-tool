import bpy
import os
from math import radians

# This Blender script will render the animation from 8 angles for use as a monster in Diablo
#
# How to use:
# 1: Place the character at the center of the scene, facing the same way as Suzanne in the template
# 2: Configure the render Output path and resolution (the sprite size)
# 3: Press play in the script editor
#
# It can also be run without opening Blender:
#   blender -b monster.blend -o /output/folder/ -P render-sprite.py
#
# The camera, sun and shadow floor are parented to the Turntable, which is rotated around the
# character, so nothing has to be selected and the character itself is never changed.
#
# Next create a new sprite in D1GT and drag and drop the images from each output
# folder in to the view area, regroup the sprite frames and save your sprite as .cl2

scene = bpy.context.scene
turntable = bpy.data.objects['Turntable']

#angles = ['sw', 's', 'se', 'e', 'ne', 'n', 'nw', 'w']
angles = ['a2', 'a1', 'a8', 'a7', 'a6', 'a5', 'a4', 'a3']

output = scene.render.filepath
rotation = turntable.rotation_euler.z
try:
    for step, angle in enumerate(angles):
        turntable.rotation_euler.z = rotation - radians(45 * step)
        scene.render.filepath = os.path.join(output, angle, '')
        bpy.ops.render.render(animation=True)
finally:
    turntable.rotation_euler.z = rotation
    scene.render.filepath = output
