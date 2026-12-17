"""Builds head.blend, the Loose Head: the head of the mannequin with the drop and the icon of the club.

blender -b modeling/club.blend -P head.py -- modeling/mannequin.blend head.blend
blender -b head.blend -S Drop -a     and     blender -b head.blend -S Icon -a
"""
import sys

import bmesh
import bpy

D = bpy.data
MANNEQUIN, OUT = sys.argv[sys.argv.index('--') + 1:][:2]
with D.libraries.load(MANNEQUIN) as (source, target):
    target.objects = ['Mannequin']
body = target.objects[0]
group = body.vertex_groups['head'].index
mesh = body.data.copy()
mesh.name = 'Head'
b = bmesh.new()
b.from_mesh(mesh)
weights = b.verts.layers.deform.active
bmesh.ops.delete(b, geom=[v for v in b.verts if v[weights].get(group, 0) < .5], context='VERTS')
size = [(min(v.co[i] for v in b.verts), max(v.co[i] for v in b.verts)) for i in range(3)]
print('SIZE', size)
bmesh.ops.translate(b, verts=b.verts, vec=[-(lo + hi) / 2 for lo, hi in size])
b.to_mesh(mesh)
b.free()

drop, icon = D.objects['Club'], D.objects['Club icon']
drop.data = icon.data = mesh
drop.name, icon.name = 'Head', 'Head icon'
drop.scale = (1.35,) * 3   # a bit larger than it is, or it gets lost on the floor
icon.scale = (2.2,) * 3
icon.location.z = 0   # in the middle of an icon a third as high as the one of the club
icon.rotation_euler = (-.45, 0, .62)
for layer in drop.animation_data.action.layers:   # it lands on its side, not on its middle
    for curve in layer.strips[0].channelbags[0].fcurves:
        if curve.data_path == 'location':
            curve.keyframe_points[-1].co.y = .16
            curve.update()
D.scenes['Icon'].render.resolution_y = 28
D.scenes['Drop'].render.filepath, D.scenes['Icon'].render.filepath = '//head/drop/', '//head/icon/'
for o in list(D.objects):
    if o.name.startswith('Mannequin'):
        D.objects.remove(o)
D.orphans_purge(do_recursive=True)
bpy.context.preferences.filepaths.save_version = 0
bpy.ops.wm.save_as_mainfile(filepath=OUT, compress=True)
