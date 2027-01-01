"""Fitted interior liners for actual cooked 1.17 rear-open view. Never modify v2 or original."""
import bpy, math
from pathlib import Path
from mathutils import Vector, Matrix
from mathutils.bvhtree import BVHTree
R=Path(bpy.data.filepath).parent
assert bpy.data.filepath.endswith('zuk_functional_prepared_v2.blend')
B=bpy.data.objects['Zuk_Body']; C=bpy.data.objects['Zuk_Interior']; H=bpy.data.objects['Zuk_Hatch']; old=B.data
metal=bpy.data.materials['Zuk_InteriorMetal']; steel=bpy.data.materials['Zuk_Metal']; dark=bpy.data.materials['Zuk_Dark'];
# Build interior-facing layers from actual opaque outer-shell triangles. No roof primitive, no source changes.
# Retain the exact source silhouette, clipped door openings and curved roof sections. Interior metal stops at glass.
chosen=[]
for p in old.polygons:
 x,y,z=p.center; nx,ny,nz=p.normal
 if p.material_index!=0:continue
 roof=(-2.07<x<1.32 and abs(y)<.68 and z>1.70 and nz>.15)
 side=(-2.13<x<1.44 and .53<abs(y)<.77 and z>.83 and y*ny>.24 and (x<.20 or x>1.08 or z>1.68))
 if roof or side:chosen.append(p)
assert len(chosen)>100
# Use area-weighted source vertex normals to produce a continuous 13 mm offset from original metal.
N={}
for p in chosen:
 for i in p.vertices:N[i]=N.get(i,Vector())+p.normal*max(p.area,.0001)
indices=sorted(N); idx={v:i for i,v in enumerate(indices)}; verts=[old.vertices[i].co-N[i].normalized()*.013 for i in indices]; faces=[tuple(idx[i] for i in reversed(p.vertices))for p in chosen]
mesh=bpy.data.meshes.new('Zuk_Stamped_InnerSkin');mesh.from_pydata(verts,[],faces);mesh.update();skin=bpy.data.objects.new('Zuk_Stamped_InnerSkin',mesh);bpy.context.collection.objects.link(skin);mesh.materials.append(metal)
# Preserve source UV coordinates on the reversed shell for future texture adaptation.
uv=mesh.uv_layers.new(name=old.uv_layers.active.name)
for new,p in zip(mesh.polygons,chosen):
 for li,oli in zip(new.loop_indices,reversed(p.loop_indices)):uv.data[li].uv=old.uv_layers.active.data[oli].uv
 new.use_smooth=p.use_smooth
# Fitted contoured rear lower valance, behind outer bumper and in front of existing cargo-deck edge.
# Cross-section closes the actual lower aperture (original body terminates at z=.6066), while the loading lip remains clear.
# Curved/flanged edges taper into the existing jambs and sill; thickness .018m. No axle intersects this rear-most plate.
sections=[(-.566,-2.102,.575,.806),(-.535,-2.112,.578,.813),(-.40,-2.122,.585,.813),(0,-2.124,.591,.813),(.40,-2.122,.585,.813),(.535,-2.112,.578,.813),(.566,-2.102,.575,.806)]
V=[]
for y,x,lo,hi in sections:V += [(x,y,lo),(x,y,hi),(x+.018,y,lo+.004),(x+.018,y,hi)]
F=[]
for i in range(len(sections)-1):
 a=4*i;b=a+4
 F += [(a,a+1,b+1,b),(a+2,b+2,b+3,a+3),(a+1,a+3,b+3,b+1),(a,b,b+2,a+2)]
F +=[(0,2,3,1),(24,25,27,26)]
m=bpy.data.meshes.new('Zuk_Rear_Lower_Valance');m.from_pydata(V,[],F);m.update();val=bpy.data.objects.new('Zuk_Rear_Lower_Valance',m);bpy.context.collection.objects.link(val);m.materials.append(metal)
# Join shell and lower closure to existing interior, keeping the original transform, UVs and material slots.
bpy.ops.object.select_all(action='DESELECT');C.select_set(True);skin.select_set(True);val.select_set(True);bpy.context.view_layer.objects.active=C;bpy.ops.object.join();C=bpy.context.object;C.name='Zuk_Interior';C.data.calc_loop_triangles();print('V3_NEW_LINER',len(chosen),'faces',len(V),'valance vertices',len(C.data.loop_triangles),'new cab total tris')
# Verify inward-facing roof intersections, not mere two-sided BVH hits.
def mesh(o,M):
 m=o.data;m.calc_loop_triangles();V=[M@v.co for v in m.vertices];P=[tuple(t.vertices)for t in m.loop_triangles];return V,P,BVHTree.FromPolygons(V,P,all_triangles=True)
BV,BP,BB=mesh(B,B.matrix_world);CV,CP,CB=mesh(C,C.matrix_world)
for x in [-1.8,-1.4,-1.0,-.6,-.2,.2,.6,1.0]:
 for y in [-.42,0,.42]:
  p=Vector((x,y,1.49));direction=Vector((0,0,1));hit=CB.ray_cast(p,direction,.55);outer=BB.ray_cast(p,direction,.55)
  assert hit[0] is not None and hit[1].z<-.15 and hit[0].z<1.92,(x,y,hit)
  assert outer[0] is not None and hit[0].z<=outer[0].z+.001,(x,y,hit,outer)
print('ROOF_UPWARD_RAYS PASS 24 real inward-facing intersections')
# Deck floor down-facing closure remains true; rear opening stopped below sill but open above it.
for y in [-.48,-.30,0,.30,.48]:
 for z in [.63,.69,.76,.80]:
  h=CB.ray_cast(Vector((-3,y,z)),Vector((1,0,0)),1.12)
  assert h[0] is not None and h[1].x<-.10,(y,z,h)
 for z in [.91,1.04,1.40]:
  h=CB.ray_cast(Vector((-3,y,z)),Vector((1,0,0)),.98)
  assert h[0] is None,(y,z,h)
print('REAR_VALANCE 20 rays blocked below sill; 15 upper cargo rays clear')
for x in [-1.8,-1.4,-1.0,-.6,-.2]:
 for y in [-.42,0,.42]:
  h=CB.ray_cast(Vector((x,y,1.1)),Vector((0,0,-1)),.5); assert h[0] is not None and h[1].z>.1,(x,y,h)
print('CARGO_FLOOR downward 15 rays pass')
# Export only derivative pieces. Keep v2 source + files intact.
F=R/'fbx_v3';F.mkdir(exist_ok=True)
def export(name,objects):
 bpy.ops.object.select_all(action='DESELECT');orig={o.name:o.location.copy()for o in objects}
 for o in objects:o.select_set(True);o.location=(0,0,0)
 bpy.context.view_layer.objects.active=objects[0]
 bpy.ops.export_scene.fbx(filepath=str(F/(name+'.fbx')),use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',bake_anim=False,path_mode='AUTO',add_leaf_bones=False)
 for o in objects:o.location=orig[o.name]
export('SM_Zuk_Interior',[C]);export('SM_Zuk_Complete',[B,C]);out=R/'zuk_functional_prepared_v3.blend';assert not out.exists();bpy.ops.wm.save_as_mainfile(filepath=str(out),check_existing=False);print('V3_DERIVATIVE_EXPORTED',str(out))
