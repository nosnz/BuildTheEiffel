"""Adapt the legally obtained Lionsharp Zuk without replacing the artist's geometry.
Input: zuk_wheels_prepared.blend. Output: separate functional doors/hatch, body,
interior and animation pivots. No render and no Unreal editor operation.
"""
import bpy,bmesh,json,math
from pathlib import Path
from mathutils import Vector,Matrix
from mathutils.geometry import tessellate_polygon
ROOT=Path(bpy.data.filepath).resolve().parent
assert ROOT.name=='vendor_zuk'
source=bpy.data.objects['Zuk_Body_OriginalClosed'];m=source.data;m.calc_loop_triangles()
assert len(m.loop_triangles)==6641
uvs=m.uv_layers.active.data
normal_data=m.corner_normals
# Polygon coordinates are physically sampled on the original artist's door seams in its 2048px UV atlas.
# The wheel-arch bend is nonconvex, so triangulate cutter polygons then subtract the union.
PX={
 'Front_Right':[(846,976),(1110,976),(1110,510),(930,510),(914,545),(883,587),(846,624)],
 'Front_Left':[(842,1522),(1110,1522),(1110,1980),(930,1980),(915,1942),(880,1906),(842,1875)],
 'Hatch':[(32,1567),(452,1567),(452,1958),(32,1958)]}
PIVOT={'Front_Left':Vector((1.10,-.80,0)),'Front_Right':Vector((1.10,.80,0)),'Hatch':Vector((-2.20,0,1.81))}
def cutter_tris(vs):
 points=[Vector((x/2048,1-y/2048)) for x,y in vs]
 return [[points[i] if isinstance(i,int) else i for i in t] for t in tessellate_polygon([points])]
CUT={k:cutter_tris(vs) for k,vs in PX.items()}

def material(name,color,rough=.7,metal=0):
 mt=bpy.data.materials.new(name);mt.diffuse_color=(*color,1);mt.use_nodes=True
 node=mt.node_tree.nodes.get('Principled BSDF');node.inputs['Base Color'].default_value=(*color,1);node.inputs['Roughness'].default_value=rough;node.inputs['Metallic'].default_value=metal
 return mt
atlas=bpy.data.materials['zuk'];atlas.name='Zuk_Atlas';atlas.use_nodes=True
# Earlier Blender 2.6x materials may have no modern shader connections. Set up packed original maps.
n=atlas.node_tree.nodes;l=atlas.node_tree.links;n.clear();o=n.new('ShaderNodeOutputMaterial');b=n.new('ShaderNodeBsdfPrincipled');b.inputs['Roughness'].default_value=.65
tex=n.new('ShaderNodeTexImage');tex.image=bpy.data.images['diffuse'];l.new(tex.outputs['Color'],b.inputs['Base Color'])
nt=n.new('ShaderNodeTexImage');nt.image=bpy.data.images['normal'];nt.image.colorspace_settings.name='Non-Color';nm=n.new('ShaderNodeNormalMap');nm.inputs['Strength'].default_value=.6;l.new(nt.outputs['Color'],nm.inputs['Color']);l.new(nm.outputs['Normal'],b.inputs['Normal']);l.new(b.outputs[0],o.inputs['Surface'])
glass=atlas.copy();glass.name='Zuk_Glass';gn=glass.node_tree.nodes.get('Principled BSDF');gn.inputs['Roughness'].default_value=.30;gn.inputs['Alpha'].default_value=.58
inside=material('Zuk_InteriorMetal',(.16,.21,.23),.82,.15)
rubber=material('Zuk_Rubber',(.025,.025,.023),.88)
seat=material('Zuk_Seat',(.13,.15,.13),.79)
seat_edge=material('Zuk_SeatEdge',(.072,.086,.080),.85)
wood=material('Zuk_Wood',(.23,.16,.09),.85)
wood2=material('Zuk_WoodDark',(.18,.12,.068),.86)
metal=material('Zuk_Metal',(.24,.25,.24),.57,.55)
dark=material('Zuk_Dark',(.045,.048,.045),.76)
gauge=material('Zuk_Gauge',(.68,.65,.49),.5,.1)
materials=[atlas,glass,inside,rubber,seat,seat_edge,wood,wood2,metal,dark,gauge]
# Split individual components first, so original handles/mirrors/windows move with the doors.
adj=[[] for v in m.vertices]
for e in m.edges:
 a,b=e.vertices;adj[a].append(b);adj[b].append(a)
seen=set();parts=[];owner={}
for i in range(len(adj)):
 if i in seen:continue
 part=[];stack=[i];seen.add(i)
 while stack:
  v=stack.pop();part.append(v);owner[v]=len(parts)
  for w in adj[v]:
   if w not in seen:seen.add(w);stack.append(w)
 parts.append(part)
main=max(range(len(parts)),key=lambda i:len(parts[i]));assert len(parts[main])==1941
attrs={};glass_parts=set()
for i,part in enumerate(parts):
 if i==main:continue
 ps=[m.vertices[j].co for j in part];lo=Vector([min(v[k] for v in ps) for k in range(3)]);hi=Vector([max(v[k] for v in ps) for k in range(3)]);c=(lo+hi)*.5;s=hi-lo
 # Door window, mirror, door latch and their separate small components are grouped geometrically.
 if .34<c.x<1.135 and abs(c.y)>.59 and .48<c.z<1.76 and s.x<.68 and s.z<.64:
  attrs[i]='Front_Right' if c.y>0 else 'Front_Left'
 elif c.x<-2.035 and abs(c.y)<.53 and .58<c.z<1.715 and s.y<1.08:
  attrs[i]='Hatch'
 # Large thin original glass pieces. Keep black rubber perimeter on the body atlas.
 if c.z>1.11 and .30<s.z<.63 and ((s.y<.10 and s.x>.26 and abs(c.y)>.55) or (s.x<.32 and s.y>.50 and abs(c.y)<.10)):
  glass_parts.add(i)
print('DOOR_ATTACHED_COMPONENTS',[(k,sum(len(parts[i]) for i,v in attrs.items() if v==k),sum(v==k for v in attrs.values())) for k in CUT],'glass',len(glass_parts))

# Vertex record carries position, UV and the original corner normal through exact interpolated UV cuts.
# Never change the artist's UVs or exterior texture.
def interp(a,b,t):return (a[0].lerp(b[0],t),a[1].lerp(b[1],t),a[2].lerp(b[2],t).normalized())
def distance(p,a,b,sign):
 e=b-a;q=p[1]-a
 return sign*(e.x*q.y-e.y*q.x)
def split_line(poly,a,b,sign):
 yes=[];no=[]
 prev=poly[-1];pd=distance(prev,a,b,sign)
 for cur in poly:
  cd=distance(cur,a,b,sign);pa=pd>=-1e-10;ca=cd>=-1e-10
  if pa!=ca:
   t=pd/(pd-cd);v=interp(prev,cur,t);yes.append(v);no.append(v)
  (yes if ca else no).append(cur);prev,pd=cur,cd
 return yes,no

def clean(poly):
 out=[]
 for v in poly:
  if not out or (v[0]-out[-1][0]).length>1e-7:out.append(v)
 if len(out)>2 and (out[0][0]-out[-1][0]).length<1e-7:out.pop()
 if len(out)<3:return []
 if sum((out[i][0]-out[0][0]).cross(out[i+1][0]-out[0][0]).length for i in range(1,len(out)-1))<1e-10:return []
 return out

def subtract_triangle(poly,cutter):
 a,b,c=cutter;sign=1 if (b-a).cross(c-a)>0 else -1
 inp=poly;outside=[]
 for i in range(3):
  if not inp:break
  inp,o=split_line(inp,cutter[i],cutter[(i+1)%3],sign);inp=clean(inp);o=clean(o)
  if o:outside.append(o)
 return inp,outside

def split_poly(poly,key):
 remaining=[poly];inside_polys=[]
 for cutter in CUT[key]:
  nxt=[]
  for poly in remaining:
   a,b=subtract_triangle(poly,cutter)
   if a:inside_polys.append(a)
   nxt.extend(b)
  remaining=nxt
  if not remaining:break
 return inside_polys,remaining

panels={k:[] for k in CUT};accessory={k:[] for k in CUT};body=[];cut_count={k:0 for k in CUT}
for t in m.loop_triangles:
 rec=[(m.vertices[v].co.copy(),uvs[l].uv.copy(),normal_data[l].vector.copy()) for v,l in zip(t.vertices,t.loops)]
 part=owner[t.vertices[0]];assert all(owner[v]==part for v in t.vertices)
 mat=1 if part in glass_parts else 0
 if part!=main:
  if part in attrs:accessory[attrs[part]].append((rec,mat))
  else:body.append((rec,mat))
  continue
 cx=sum(v[0].x for v in rec)/3;cy=sum(v[0].y for v in rec)/3;cz=sum(v[0].z for v in rec)/3
 possible=[]
 if .25<cx<1.25 and abs(cy)>.52 and .4<cz<1.8:possible.append('Front_Right' if cy>0 else 'Front_Left')
 if cx<-1.95 and .53<cz<1.81:possible.append('Hatch')
 remaining=[rec]
 for k in possible:
  out=[]
  for poly in remaining:
   yes,no=split_poly(poly,k)
   for q in yes:panels[k].append((q,0));cut_count[k]+=1
   out.extend(no)
  remaining=out
 for q in remaining:body.append((q,0))
print('CUT_PANELS',cut_count)
assert all(cut_count[k]>45 for k in CUT),cut_count

def mesh_obj(name,records,pivot=Vector((0,0,0))):
 """Merge geometric positions but keep original corner UVs/normals, including seam cuts."""
 verts=[];faces=[];norms=[];uvdata=[];mids=[];lookup={}
 for poly,mi in records:
  if not clean(poly):continue
  # triangulate the clipped convex fragment; consistent winding, never interpolate across an atlas seam.
  for i in range(1,len(poly)-1):
   face=[];curruv=[];currno=[]
   for v,u,n in (poly[0],poly[i],poly[i+1]):
    p=v-pivot;q=tuple(round(c,6) for c in p)
    if q not in lookup:lookup[q]=len(verts);verts.append(tuple(p))
    face.append(lookup[q]);curruv.append(tuple(u));currno.append(tuple(n))
   if len(set(face))<3:continue
   faces.append(face);uvdata.extend(curruv);norms.extend(currno);mids.append(mi)
 data=bpy.data.meshes.new(name);data.from_pydata(verts,[],faces);data.update()
 for mt in materials:data.materials.append(mt)
 layer=data.uv_layers.new(name='AtlasUV')
 for i,u in enumerate(uvdata):layer.data[i].uv=u
 for p,mi in zip(data.polygons,mids):p.material_index=mi;p.use_smooth=mi<2
 if len(norms)==len(data.loops):data.normals_split_custom_set(norms)
 ob=bpy.data.objects.new(name,data);bpy.context.collection.objects.link(ob);ob.location=pivot
 return ob

def close_panel(records,key):
 # 2.4 cm stamped metal: same exact exterior, inner leaf and edge rim behind the seam.
 offset=Vector((.020,0,0)) if key=='Hatch' else Vector((0,-.020 if key=='Front_Right' else .020,0))
 out=list(records);edge={}
 center=sum((v for poly,mi in records for v,u,n in poly),Vector())/sum(len(poly) for poly,mi in records)
 def inner(v):
  d=center-v
  if key=='Hatch':d.x=0
  else:d.y=0
  return v+offset+d*.018
 def seam(a,b):
  aa,bb=a[1]*2048,b[1]*2048;pts=[Vector((x,2048-y)) for x,y in PX[key]]
  for i,q in enumerate(pts):
   e=pts[(i+1)%len(pts)]-q
   def on(t):
    d=t-q;return abs(e.cross(d))/e.length<.05 and -.05<=d.dot(e)/e.length<=e.length+.05
   if on(aa) and on(bb):return True
  return False
 for poly,mi in records:
  back=[(inner(v),u,-n) for v,u,n in reversed(poly)];out.append((back,2))
  for a,b in zip(poly,poly[1:]+poly[:1]):
   ka=tuple(round(x,5) for x in a[0]);kb=tuple(round(x,5) for x in b[0]);k=tuple(sorted((ka,kb)))
   if k in edge:edge.pop(k)
   else:edge[k]=(a,b)
 for a,b in edge.values():
  if not seam(a,b):continue
  n=(b[0]-a[0]).cross(offset).normalized()
  out.append(([(a[0],a[1],n),(b[0],b[1],n),(inner(b[0]),b[1],n),(inner(a[0]),a[1],n)],3))
 return out

# Add narrow inner weather seals along the clipped aperture. These close the original dark seam,
# moving door thickness remains within the opening so no painted surface is duplicated when shut.
body_ob=mesh_obj('Zuk_Body',body)
doors=[]
for key in CUT:
 ob=mesh_obj('Zuk_'+key,close_panel(panels[key],key)+accessory[key],PIVOT[key]);doors.append(ob)
 print('DOOR_PART',ob.name,'loc',tuple(ob.location),'tris',len(ob.data.polygons),'bbox',tuple(ob.dimensions))
# Useful original cabin blinders remain; add plausible inner floor, cargo deck and working cabin.
inter=[]
def cube(name,loc,dimensions,mt,bevel=.018,rot=(0,0,0)):
 bpy.ops.mesh.primitive_cube_add(size=1,location=loc,rotation=rot);ob=bpy.context.object;ob.name=name;ob.dimensions=dimensions
 bpy.ops.object.transform_apply(location=False,rotation=False,scale=True);ob.data.materials.append(mt)
 if bevel:
  b=ob.modifiers.new('Stamped edge','BEVEL');b.width=bevel;b.segments=2
  bpy.ops.object.modifier_apply(modifier=b.name)
 inter.append(ob);return ob

def cyl(name,loc,radius,depth,mt,rotation=(0,0,0),vertices=24):
 bpy.ops.mesh.primitive_cylinder_add(vertices=vertices,radius=radius,depth=depth,location=loc,rotation=rotation)
 ob=bpy.context.object;ob.name=name;ob.data.materials.append(mt);inter.append(ob);return ob
# Grounded dark chassis floor, load deck above wheel intrusions and a defined loading sill.
cube('Cab floor',(.83,0,.78),(1.14,1.15,.055),dark,.018)
cube('Cargo deck under frame',(-.87,0,.77),(2.28,1.20,.06),inside,.012)
for i in range(8):
 cube('Cargo deck plank',(-.87,-.525+i*.15,.815),(2.24,.146,.032),wood if i%3 else wood2,.006)
cube('Load sill',(-2.01,0,.785),(.135,1.135,.06),metal,.012)
for s in (-1,1):
 # Inner lower wall liners, wheel covers and reinforcement rails only in cargo space, not in doorway.
 cube('Cargo pressed-metal liner',(-.87,s*.575,1.035),(2.16,.045,.45),inside,.015)
 cube('Cargo wall rail',(-.86,s*.55,1.27),(2.12,.045,.08),metal,.014)
 cube('Cargo deck side reinforcement',(-1.22,s*.51,.845),(.72,.10,.08),inside,.02)
 cube('Cab sill',(.72,s*.55,.76),(.85,.08,.08),metal,.014)
 # Seat mounting, vinyl cushion and contoured backrest facing forward.
 cube('Seat mount',(.49,s*.30,.86),(.40,.37,.17),metal,.025)
 cube('Seat cushion',(.53,s*.30,1.005),(.47,.43,.13),seat,.052)
 cube('Seat back',(.285,s*.30,1.22),(.12,.43,.48),seat,.045,(0,-.10,0))
 cube('Seat piping',(.525,s*.30,1.065),(.425,.37,.022),seat_edge,.012)
 cube('Roof cargo beam',(-.87,s*.45,1.735),(2.16,.045,.045),inside,.012)
# Driver facing +X. Instruments visible through opened cab door, cargo remains free behind cab.
cube('Dashboard',(1.37,0,1.32),(.30,1.14,.18),inside,.04,(0,.07,0))
cube('Dashboard shelf',(1.42,0,1.26),(.36,1.08,.075),dark,.014)
cyl('Speedometer frame',(1.21,-.30,1.38),.075,.028,metal,(0,math.pi/2,0),24)
cyl('Speedometer face',(1.193,-.30,1.38),.061,.012,gauge,(0,math.pi/2,0),24)
cyl('Steering shaft',(1.16,-.31,1.22),.024,.29,metal,(0,math.pi/2-.23,0),16)
bpy.ops.mesh.primitive_torus_add(major_segments=32,minor_segments=8,major_radius=.167,minor_radius=.017,location=(1.03,-.31,1.26),rotation=(0,math.pi/2-.23,0));o=bpy.context.object;o.name='Steering wheel';o.data.materials.append(rubber);inter.append(o)
for a in (0,2*math.pi/3,4*math.pi/3):
 cube('Steering wheel spoke',(1.03,-.31+.077*math.cos(a),1.26+.077*math.sin(a)),(.021,.15,.022),metal,.006,(a,0,0))
for i in range(3):cube('Pedal',(1.32,-.44+i*.11,.825),(.11,.065,.028),rubber,.008,(0,.30,0))
cyl('Gear stick',(.72,0,1.0),.018,.31,metal,(0,.3,0),16);cyl('Gear lever knob',(.77,0,1.16),.038,.052,rubber,vertices=20)
cube('Cab bulkhead lower',(.22,0,.98),(.07,1.14,.34),inside,.025)
# Visible rear entry crossbar and compact tow hitch, located at the official new coupling pivot.
cube('Tow hitch bar',(-2.12,0,.365),(.33,.085,.075),metal,.014)
for s in (-1,1):
 for z in (.88,1.48):
  cube('Front hinge bracket',(1.10,s*.762,z),(.075,.085,.065),metal,.009)
  cyl('Front hinge barrel',(1.10,s*.80,z),.023,.095,metal,vertices=16)
 for y in (s*.41,):
  cube('Hatch hinge bracket',(-2.15,y,1.78),(.11,.065,.09),metal,.014)
  cyl('Hatch hinge barrel',(-2.20,y,1.81),.024,.11,metal,(math.pi/2,0,0),16)
bpy.ops.mesh.primitive_uv_sphere_add(segments=16,ring_count=8,radius=.052,location=(-2.29,0,.42));o=bpy.context.object;o.name='Tow ball';o.data.materials.append(metal);inter.append(o)
# Join all genuinely separate interior primitives and apply their transforms, ground-relative origin.
bpy.ops.object.select_all(action='DESELECT')
for o in inter:o.select_set(True)
bpy.context.view_layer.objects.active=inter[0];bpy.ops.object.join();cab=bpy.context.object;cab.name='Zuk_Interior'
M=cab.matrix_world.copy();cab.data.transform(M);cab.matrix_world=Matrix.Identity(4)
# Remove only the derivative input body. Wheel meshes stay unchanged and share the textured material.
bpy.data.objects.remove(source,do_unlink=True)
wheels=sorted([o for o in bpy.context.scene.objects if o.name.startswith('Zuk_Wheel_')],key=lambda o:o.name);assert len(wheels)==4
# Original packed textures remain in source. No logo edits are baked into vendor data; a separate UE material
# remaps only the small trademark/plate UV patches, keeping the original weathered texture everywhere else.
for obj in [body_ob,cab]+doors+wheels:
 obj.data.calc_loop_triangles()
 print('DERIVATIVE_MESH',obj.name,len(obj.data.vertices),len(obj.data.loop_triangles))
# Preserve independent named meshes and real local pivots; write separate FBX files, no asset replacement.
F=ROOT/'fbx_v2';F.mkdir(exist_ok=True)
def export(name,objects):
 bpy.ops.object.select_all(action='DESELECT')
 saved={o.name:o.location.copy() for o in objects}
 for o in objects:o.select_set(True);o.location=(0,0,0)
 bpy.context.view_layer.objects.active=objects[0]
 bpy.ops.export_scene.fbx(filepath=str(F/(name+'.fbx')),use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',bake_anim=False,path_mode='AUTO',add_leaf_bones=False)
 for o in objects:o.location=saved[o.name]
export('SM_Zuk_Body',[body_ob]);export('SM_Zuk_Interior',[cab]);export('SM_Zuk_Complete',[body_ob,cab]);
for obj in doors+wheels:export('SM_'+obj.name,[obj])
# Save source file only. A second run requires an explicit new derivative filename to avoid overwriting.
out=ROOT/'zuk_functional_prepared_v2.blend';assert not out.exists(),out
bpy.ops.wm.save_as_mainfile(filepath=str(out),check_existing=False)
print('ZUK_FUNCTIONAL_SOURCE_PREPARED: no Unreal import, no render')
