"""Prepare vendor Zuk in a SEPARATE Blender file, not yet an Unreal import.
Run from the original .blend with --disable-autoexec. No original file is altered.
Door/cabin conversion deliberately waits for the selected rear-door layout.
"""
import bpy,bmesh,math
from mathutils import Vector,Matrix
from pathlib import Path
root=Path(bpy.data.filepath).resolve().parents[2]
assert root.name=='vendor_zuk',root
original=bpy.data.objects['Plane.018']
assert original.type=='MESH' and len(original.data.vertices)==7011
mesh=original.data
# Preserve the original atlas/corner UVs by cloning mesh data and slicing its connected components.
adj=[[] for v in mesh.vertices]
for edge in mesh.edges:
    a,b=edge.vertices;adj[a].append(b);adj[b].append(a)
seen=set();parts=[]
for i in range(len(adj)):
    if i in seen:continue
    stack=[i];seen.add(i);part=[]
    while stack:
        v=stack.pop();part.append(v)
        for n in adj[v]:
            if n not in seen:seen.add(n);stack.append(n)
    parts.append(part)
assert len(parts)==127

def box(part):
    ps=[original.matrix_world@mesh.vertices[v].co for v in part]
    lo=Vector(tuple(min(v[k] for v in ps) for k in range(3)))
    hi=Vector(tuple(max(v[k] for v in ps) for k in range(3)))
    return (lo+hi)*.5, (hi-lo),lo,hi

tires=[(part,*box(part)) for part in parts if len(part)==577]
rings=[(part,*box(part)) for part in parts if len(part)==97]
assert len(tires)==len(rings)==4
front=sum(c.y for part,c,*_ in tires if c.y<0)/2
rear=sum(c.y for part,c,*_ in tires if c.y>0)/2
scale=2.46/(rear-front)
# Existing game +X forward, wheelbase 2.46m, ground Z=0 and current front/rear pivots.
minz=min(lo.z for part,c,size,lo,hi in tires)
shiftx=1.24+scale*front
T=Matrix(((0,-scale,0,shiftx),(scale,0,0,0),(0,0,scale,-scale*minz),(0,0,0,1)))
Tworld=T@original.matrix_world

def part_mesh(name,ids,pivot=Vector((0,0,0))):
    data=mesh.copy();data.name=name
    bm=bmesh.new();bm.from_mesh(data);bm.verts.ensure_lookup_table()
    bmesh.ops.delete(bm,geom=[v for v in bm.verts if v.index not in ids],context='VERTS')
    assert bm.faces
    bm.to_mesh(data);bm.free()
    data.transform(Matrix.Translation(-pivot)@Tworld);data.update()
    if data.uv_layers.active is None:raise RuntimeError('Missing source atlas UVs')
    obj=bpy.data.objects.new(name,data);bpy.context.collection.objects.link(obj);obj.location=pivot
    return obj

used=set();wheels=[]
for tire,center,size,lo,hi in tires:
    match=min(rings,key=lambda r:(r[1]-center).length)
    ring,rc,rs,*_=match
    assert abs(rc.y-center.y)<.001 and abs(rc.z-center.z)<.001 and abs(abs(rc.x)-abs(center.x))<.035
    ids=set(tire+ring);assert not used&ids;used|=ids
    label=('Front' if center.y<0 else 'Rear')+('_Right' if center.x>0 else '_Left')
    p=T@center;obj=part_mesh('Zuk_Wheel_'+label,ids,p);wheels.append(obj)
    print('WHEEL',label,'pivot_m',tuple(round(v,5) for v in p),'vertices',len(obj.data.vertices))
body=part_mesh('Zuk_Body_OriginalClosed',set(range(len(mesh.vertices)))-used)
# Remove original source scene objects only after derivative objects are complete; materials remain packed.
for ob in list(bpy.context.scene.objects):
    if ob!=body and ob not in wheels:bpy.data.objects.remove(ob,do_unlink=True)
for i in bpy.data.images:
    if i.type=='IMAGE' and i.size[0]>0:assert i.packed_file,i.name
assert len(wheels)==4
for o in wheels+[body]:
    o.data.calc_loop_triangles();print('PART',o.name,len(o.data.loop_triangles),'tris',len(o.data.vertices),'verts')
print('SCALE',scale,'wheelbase',2.46,'BODY_AND_WHEELS_PREPARED_NOT_DOORS')
out=root/'zuk_wheels_prepared.blend';assert not out.exists(),out
bpy.ops.wm.save_as_mainfile(filepath=str(out),check_existing=False)
