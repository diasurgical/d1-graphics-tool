"""Builds workshop.blend: the load screens of the workshop, of the way to town and of a new game, from modeling/menu.blend.

blender -b modeling/menu.blend -P workshop.py -- workshop.blend
blender -b workshop.blend -S Workshop -o //workshop- -f 1      (and the same for "To town" and "New game")
"""
import sys
from math import atan, radians, tan

import bpy
from mathutils import Vector

D = bpy.data
OUT = sys.argv[sys.argv.index('--') + 1]
room = D.scenes['Main menu']
for scene in [s for s in D.scenes if s is not room]:
    D.scenes.remove(scene)
room.name = 'Workshop'
bpy.context.window.scene = room
STANDING, WALKING = D.objects['Dummy'].data, D.objects['Dummy on the left'].data


def painted(mesh, name, *colors):
    """The dummy with other colors for its wood, its joints and its paint"""
    mesh = mesh.copy()
    mesh.name = name
    for i, color in enumerate(colors):
        m = D.materials.new(f'{name} {i}')
        nodes = m.node_tree.nodes
        nodes.clear()
        diffuse, out = nodes.new('ShaderNodeBsdfDiffuse'), nodes.new('ShaderNodeOutputMaterial')
        diffuse.inputs[0].default_value = (*color, 1)
        m.node_tree.links.new(diffuse.outputs[0], out.inputs[0])
        mesh.materials[i] = m
    return mesh


dummies = D.collections['Dummies']
for o in list(dummies.objects):
    D.objects.remove(o)


def place(mesh, x, y, turn, scenes=dummies):
    o = D.objects.new(mesh.name, mesh)
    scenes.objects.link(o)
    o.location, o.rotation_euler.z = (x, y, 0), radians(turn)
    return o


YELLOW, BLACK, WHITE, BLUE, RED, GREY = (.85, .74, .08), (.05, .045, .04), (.72, .72, .70), (.16, .24, .62), (.62, .10, .07), (.30, .30, .31)
ROW = [(STANDING, 'Plain', ()), (STANDING, 'Crash', (YELLOW, BLACK, BLACK)), (STANDING, 'Porcelain', (WHITE, BLUE, GREY)),
       (STANDING, 'Painted', (BLUE, YELLOW, (.5, .25, .1))), (STANDING, 'Lacquered', (RED, BLACK, BLACK)), (STANDING, 'Iron', (GREY, BLACK, (.35, .42, .5)))]
for n, (mesh, name, colors) in enumerate(ROW):   # a row along the wall, the next ones waiting for their paint
    place(painted(mesh, name, *colors) if colors else mesh, -3.1 + n * 1.24, 1.0 + .18 * (n % 2), -14 + n * 6)
for n in range(5):
    place(STANDING, -5.6 + n * 2.75, 2.35, 0)

camera = room.camera
camera.location = (-.6, -5.2, 1.75)
camera.rotation_euler = (Vector((.1, 1.5, 1.05)) - camera.location).to_track_quat('-Z', 'Y').to_euler()
camera.data.angle = 2 * atan(tan(radians(44) / 2) * 1366 / 640)


def light(name, scene, location, energy, color, size=.2, aim=None, angle=45):
    data = D.lights.new(name, 'SPOT' if aim else 'POINT')
    data.energy, data.color, data.shadow_soft_size = energy, color, size
    o = D.objects.new(name, data)
    scene.collection.objects.link(o)
    o.location = location
    if aim:
        data.spot_size, data.spot_blend = radians(angle), 1
        o.rotation_euler = (Vector(aim) - Vector(location)).to_track_quat('-Z', 'Y').to_euler()


light('Over the row', room, (-.4, -3.2, 5.4), 1500, (1, .88, .70), .15, (-.2, 1.1, .7), 58)


def another(name, location, aim, angle):
    """A scene with the same room, its own dummies and camera"""
    bpy.ops.scene.new(type='LINK_COPY')
    scene = bpy.context.scene
    scene.name = name
    scene.collection.children.unlink(dummies)
    for o in [o for o in scene.collection.objects if o.name.startswith('Over the row')]:
        scene.collection.objects.unlink(o)
    own = D.collections.new('Dummies ' + name)
    scene.collection.children.link(own)
    data = D.cameras.new(name)
    data.sensor_fit, data.angle = 'HORIZONTAL', 2 * atan(tan(radians(angle) / 2) * 1366 / 640)
    scene.camera = D.objects.new(name, data)
    scene.collection.objects.link(scene.camera)
    scene.camera.location = location
    scene.camera.rotation_euler = (Vector(aim) - Vector(location)).to_track_quat('-Z', 'Y').to_euler()
    # the vignette is a filter on the picture of its own scene
    scene.compositing_node_group = scene.compositing_node_group.copy()
    for node in scene.compositing_node_group.nodes:
        if node.bl_idname == 'CompositorNodeRLayers':
            node.scene = scene
    return scene, own


# back to town: one walks out through the arch
town, own = another('To town', (-1.5, -3.6, 1.5), (.1, 3, 1.25), 46)
place(WALKING, .05, 2.2, 180, own)
light('On the one who leaves', town, (-1.8, -1.6, 3.6), 1100, (1, .84, .62), .1, (.05, 2.2, .9), 48)
light('Beyond the arch', town, (.3, 5.4, 2.0), 160, (1, .60, .30), .3)
bpy.context.window.scene = room

# a new game: face to face with a dummy
new, own = another('New game', (-.2, -2.6, 1.5), (0, 0, 1.2), 40)
place(D.meshes['Crash'], 0, .0, 4, own)
place(STANDING, -2.2, 1.9, 24, own)
place(STANDING, 2.2, 1.9, -24, own)
light('On its face', new, (-1.6, -2.6, 3.0), 360, (1, .86, .66), .1, (0, 0, 1.2), 36)
light('From below', new, (1.0, -1.0, .4), 22, (1, .42, .16), .15)

bpy.context.window.scene = room
D.orphans_purge(do_recursive=True)
bpy.context.preferences.filepaths.save_version = 0
bpy.ops.wm.save_as_mainfile(filepath=OUT, compress=True)
