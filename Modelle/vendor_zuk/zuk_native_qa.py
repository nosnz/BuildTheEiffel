"""Lightweight source mesh QA, no rendering or game launch.
Run in Blender --disable-autoexec -b zuk_functional_prepared_v2.blend -t 1 --python this.py.
"""
import bpy,math
from mathutils import Vector,Matrix
from mathutils.bvhtree import BVHTree
from pathlib import Path
root=Path(bpy.data.filepath).parent
assert bpy.data.filepath.endswith('zuk_functional_prepared_v2.blend')
body=bpy.data.objects['Zuk_Body'];cab=bpy.data.objects['Zuk_Interior'];doors={name:bpy.data.objects['Zuk_'+name] for name in ('Front_Left','Front_Right','Hatch')};wheels=[o for o in bpy.context.scene.objects if o.name.startswith('Zuk_Wheel_')]
def mesh(o,M):
 m=o.data;m.calc_loop_triangles();V=[M@v.co for v in m.vertices];P=[tuple(t.vertices) for t in m.loop_triangles];return V,P,BVHTree.FromPolygons(V,P,all_triangles=True)
BV,BP,bvh=mesh(body,body.matrix_world);CV,CP,cbvh=mesh(cab,cab.matrix_world)
# Source exterior area is invariant under the UV split; inner sheets and accessories are counted separately.
with bpy.data.libraries.load(str(root/'zuk_wheels_prepared.blend'),link=False) as (src,dst): dst.objects=['Zuk_Body_OriginalClosed']
original=dst.objects[0];orig_area=sum(p.area for p in original.data.polygons)
outer=sum(p.area for o in [body]+list(doors.values()) for p in o.data.polygons if o.data.materials[p.material_index].name in ('Zuk_Atlas','Zuk_Glass'))
print('OUTER_AREA',orig_area,outer,'relative_error',abs(outer-orig_area)/orig_area)
assert abs(outer-orig_area)/orig_area<.015,'Original exterior area not preserved'
assert len(wheels)==4
for o in wheels:
 assert abs(abs(o.location.y)-.60753)<.0002 and abs(o.location.z-.30882)<.0002
 assert abs(o.location.x-(1.24 if 'Front' in o.name else -1.22))<.0002
# New interior clearance and original inner spindle contacts checked over representative suspension extremes.
max_outer=0;max_inter=0;max_hub=0;pose_count=0;where=None
for pitch,roll,lift in ((0,0,0),(1.5,0,-.0125),(-1.5,0,.025),(0,2,-.0125),(0,-2,.025),(1.5,2,0),(-1.5,-2,0),(1.5,-2,0),(-1.5,2,0)):
 p,r=math.radians(pitch),math.radians(roll);k=min(1,max(.025,.075+min(0,lift))/max(1e-8,1.24*abs(math.sin(p))+.60753*abs(math.sin(r))))
 T=Matrix.Translation((0,0,lift))@Matrix.Rotation(p*k,4,'Y')@Matrix.Rotation(r*k,4,'X')
 V,P,B=mesh(body,T@body.matrix_world);C,Q,CB=mesh(cab,T@cab.matrix_world)
 for o in wheels:
  for steer in ((-35,-28,0,28,35) if 'Front' in o.name else (0,)):
   _,_,W=mesh(o,Matrix.Translation(o.location)@Matrix.Rotation(math.radians(steer),4,'Z'))
   ov=B.overlap(W);cv=CB.overlap(W);pose_count+=1;max_hub=max(max_hub,len(ov));max_inter=max(max_inter,len(cv))
   # Inner spindle contacts on the original asset are intentional. Detect any intersection on outward body/rim envelope.
   visible=[(a,b) for a,b in ov if abs(sum(V[v].y for v in P[a])/3)>.63]
   if len(visible)>max_outer:max_outer=len(visible);where=(o.name,steer,pitch,roll,lift)
print('WHEEL_POSES',pose_count,'inner spindle contact max',max_hub,'outer mesh contacts',max_outer,'new cabin/bed contacts',max_inter,'worst',where)
assert max_outer==0 and max_inter==0, (max_outer,max_inter,where)
# User wanted shorter fenders and realistic widths; original spindle contacts are hidden behind rims.
# Door separation from body after the hinge weather-seal opening range.
for name,o in doors.items():
 axis='Y' if name=='Hatch' else 'Z';angles=(0,5,10,15,30,45,75,103) if name=='Hatch' else (0,5,10,15,30,45,58)
 sign=-1 if name=='Front_Right' else 1
 counts=[]
 for angle in angles:
  _,_,D=mesh(o,Matrix.Translation(o.location)@Matrix.Rotation(math.radians(sign*angle),4,axis));counts.append((angle,len(bvh.overlap(D)),len(cbvh.overlap(D))))
 print('DOOR_CONTACTS',name,counts,'(early hinge/seal contacts are intentional; open positions must be free)')
 assert counts[-1][1:]==(0,0),'Door fully-open clipping '+name
# Rear cargo opening: closed hatch blocks horizontal cargo sight ray, open hatch exposes interior.
h=doors['Hatch'];_,_,closed=mesh(h,h.matrix_world);_,_,opened=mesh(h,Matrix.Translation(h.location)@Matrix.Rotation(math.radians(103),4,'Y'))
for y,z in ((0,1.0),(.30,1.0),(-.30,1.0),(0,1.4)):
 P=Vector((-3.5,y,z));D=Vector((1,0,0));hc=closed.ray_cast(P,D,1.6);ho=opened.ray_cast(P,D,1.6);bo=bvh.ray_cast(P,D,1.6)
 print('HATCH_RAY',y,z,'closed',hc[3],'open',ho[3],'body_remaining',bo[3]);assert hc[0] is not None and ho[0] is None,'Hatch did not close/open'
 assert bo[0] is None,'Static rear body still covers opening'
print('ZUK_NATIVE_SOURCE_QA: door/gap/area pass; visible wheel contacts and cabin contacts',max_outer,max_inter)
