"""Remove precisely the modern TDF transmitter complex that intersects NE tower foundation."""
import bpy,bmesh,collections,math
from pathlib import Path
root=Path(r'D:\BuildTheEiffel')
original=root/'Saved/LumenQA/QA1181-20261230/MapClip/SM_S_10_10.fbx.before'
out=root/'Modelle/fbx/SM_S_10_10.fbx'
bpy.ops.wm.read_factory_settings(use_empty=True)
# FBX importer checks extension, use the original file while untouched.
bpy.ops.import_scene.fbx(filepath=str(out))
obj=next(o for o in bpy.context.scene.objects if o.type=='MESH')
assert len(obj.data.polygons)==1339
mesh=obj.data
coords=[obj.matrix_world@v.co for v in mesh.vertices]
def target(p):
    return all(41<=coords[i].x<=58 and -111<=coords[i].y<=-60 for i in p.vertices)
bad=[p.index for p in mesh.polygons if target(p)]
assert len(bad)==58,len(bad)
# No other faces cross the target region; ensure all its extents match the OSM complex.
pts=[coords[i] for p in mesh.polygons if target(p) for i in p.vertices]
assert min(v.x for v in pts)>41.16 and max(v.x for v in pts)<57.97
assert min(v.y for v in pts)>-110.18 and max(v.y for v in pts)<-61.12
assert max(v.z for v in pts)<3.61 and min(v.z for v in pts)>-.01
# Check the actual foundation envelope, outer edge 64.02m, touches front wall.
assert max(v.y for v in pts)>-64.02
def facekey(p,ob):
    return tuple(sorted(tuple(round(c,3) for c in ob.matrix_world@ob.data.vertices[i].co) for i in p.vertices))
untouched=collections.Counter(facekey(p,obj)for p in mesh.polygons if p.index not in bad)
bm=bmesh.new();bm.from_mesh(mesh);bm.faces.ensure_lookup_table()
bmesh.ops.delete(bm,geom=[bm.faces[i] for i in bad],context='FACES')
bm.to_mesh(mesh);bm.free();mesh.update()
assert len(mesh.polygons)==1281
assert collections.Counter(facekey(p,obj)for p in mesh.polygons)==untouched
assert len(mesh.uv_layers)==2 and len(mesh.color_attributes)>=1
bpy.ops.object.select_all(action='DESELECT');obj.select_set(True);bpy.context.view_layer.objects.active=obj
bpy.ops.export_scene.fbx(filepath=str(out),use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',bake_anim=False,colors_type='SRGB')
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=str(out))
o=next(o for o in bpy.context.scene.objects if o.type=='MESH')
assert len(o.data.polygons)==1281
assert collections.Counter(facekey(p,o)for p in o.data.polygons)==untouched
assert len(o.data.uv_layers)==2 and len(o.data.color_attributes)>=1
print('KZ_MAP_CLIP_FBX_PASS removed=58 remaining=1281 geometry_unchanged=True uv_layers=2 vertex_colors_preserved=True')