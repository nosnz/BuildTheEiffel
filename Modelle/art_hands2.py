# Sculpted period work gloves for first-person and bench grips. Original geometry, no stock mesh.
# Smooth continuous finger sweeps + voxel union; no disconnected spheres or bulb joints.
ROOT='D:/BuildTheEiffel/'
q=open(ROOT+'Modelle/modelle.py',encoding='utf8').read(); exec(q[:q.index('# ---------------------------------------------------------------- Block')])
from math import sin,cos,pi,sqrt,copysign
LEDER=hx('A87C52'); LEDERD=hx('87613F'); NAHT=hx('785536'); HEMD=hx('D8D2BD'); BUND=hx('B1AA96')
# Smooth polyline with a tapering oval section; nearly flattened inner finger pad.
def catmull(P,t):
    n=len(P)-1; u=min(n-.000001,max(0,t*n)); i=int(u); v=u-i
    a=P[max(0,i-1)];b=P[i];c=P[min(n,i+1)];d=P[min(n,i+2)]
    return .5*((2*b)+(-a+c)*v+(2*a-5*b+4*c-d)*v*v+(-a+3*b-3*c+d)*v*v*v)
def sweep(b,points,transverse,width,radius):
    P=[Vector(p) for p in points]; A=Vector(transverse); rings=[]; steps=20; seg=14
    for i in range(steps+1):
        t=i/steps; p=catmull(P,t); T=(catmull(P,min(1,t+.002))-catmull(P,max(0,t-.002))).normalized()
        N=(A-A.dot(T)*T).normalized(); B=T.cross(N).normalized()
        # Smooth taper near tip instead of a separate rounded ball or rectangular cap.
        fade=(max(.025,1-((t-.86)/.14)**2)**.5 if t>.86 else 1); r=radius*(1-.18*t)*fade; w=width*(1-.14*t)*fade
        ring=[]
        for k in range(seg):
            a=k*2*pi/seg; c=cos(a);s=sin(a); c=copysign(abs(c)**.88,c);s=copysign(abs(s)**.88,s)
            ring.append(b.verts.new(p+N*(c*w)+B*(s*r)))
        rings.append(ring)
    for i in range(steps):
        for j in range(seg): b.faces.new((rings[i][j],rings[i][(j+1)%seg],rings[i+1][(j+1)%seg],rings[i+1][j]))
    b.faces.new(rings[0][::-1]); b.faces.new(rings[-1])
def palm(b,sections,axis='X'):
    # Squashed, slightly angular palm profile. z/y width and thickness change along the wrist.
    K=22; rows=[]
    for x,y,z,thick,wide in sections:
        row=[]
        for j in range(K):
            a=j*2*pi/K; c=cos(a);s=sin(a);c=copysign(abs(c)**.90,c);s=copysign(abs(s)**.90,s)
            row.append(b.verts.new((x,y+c*thick,z+s*wide) if axis=='X' else (x,y+s*wide,z+c*thick)))
        rows.append(row)
    for i in range(len(rows)-1):
        for j in range(K): b.faces.new((rows[i][j],rows[i][(j+1)%K],rows[i+1][(j+1)%K],rows[i+1][j]))
    b.faces.new(rows[0][::-1]);b.faces.new(rows[-1])
def sculpt(b,clear=None):
    bmesh.ops.recalc_face_normals(b,faces=b.faces[:]); me=bpy.data.meshes.new('sculpt');b.to_mesh(me);b.free();ob=bpy.data.objects.new('sculpt',me);bpy.context.scene.collection.objects.link(ob)
    bpy.ops.object.select_all(action='DESELECT');ob.select_set(True);bpy.context.view_layer.objects.active=ob
    # Unify finger roots, thumb and palm into one smooth manifold, not a series of capsules.
    ob.data.remesh_voxel_size=.00115;ob.data.remesh_voxel_adaptivity=0.0;bpy.ops.object.voxel_remesh()
    sm=ob.modifiers.new('Leather form','SMOOTH');sm.factor=.65;sm.iterations=5;bpy.ops.object.modifier_apply(modifier=sm.name)
    # Real shaft hole, not mesh poking through a grab. Exact boolean subtract with generous clearance.
    if clear:
        C,ax,r=clear;bpy.ops.mesh.primitive_cylinder_add(vertices=64,radius=r,depth=.22,location=C,rotation=(pi/2,0,0) if ax=='Y' else (0,0,0));tool=bpy.context.object
        bpy.context.view_layer.objects.active=ob;ob.select_set(True);tool.select_set(False)
        mod=ob.modifiers.new('Grip clearance','BOOLEAN');mod.operation='DIFFERENCE';mod.solver='EXACT';mod.object=tool;bpy.ops.object.modifier_apply(modifier=mod.name);bpy.data.objects.remove(tool,do_unlink=True)
    # Final uniform remesh removes exact-Boolean slivers and guarantees a continuous watertight skin.
    bpy.context.view_layer.objects.active=ob;ob.select_set(True);ob.data.remesh_voxel_size=.00165;ob.data.remesh_voxel_adaptivity=0.0;bpy.ops.object.voxel_remesh()
    sm=ob.modifiers.new('Final leather smoothing','SMOOTH');sm.factor=.35;sm.iterations=2;bpy.ops.object.modifier_apply(modifier=sm.name)
    out=bmesh.new();out.from_mesh(ob.data);bpy.data.objects.remove(ob,do_unlink=True);bmesh.ops.recalc_face_normals(out,faces=out.faces[:])
    # Decimation may leave tiny triangular boundary loops at Boolean intersections; close those.
    bmesh.ops.remove_doubles(out,verts=out.verts[:],dist=.000001)
    boundary=[e for e in out.edges if e.is_boundary]
    if boundary: bmesh.ops.holes_fill(out,edges=boundary,sides=0)
    bmesh.ops.recalc_face_normals(out,faces=out.faces[:])
    # Verify connectedness and watertight surface (remesh/Boolean both expected manifold).
    visited=set(); groups=[]
    for v in out.verts:
        if v in visited:continue
        todo=[v];visited.add(v);group=[]
        while todo:
            a=todo.pop();group.append(a)
            for e in a.link_edges:
                c=e.other_vert(a)
                if c not in visited:visited.add(c);todo.append(c)
        groups.append(group)
    groups.sort(key=len,reverse=True)
    # Boolean cutter may isolate microscopic leather fragments in the grip hole; remove those only.
    if len(groups)>1:
        assert sum(len(g) for g in groups[1:]) < len(groups[0])*.025, [len(g) for g in groups]
        bmesh.ops.delete(out,geom=[v for g in groups[1:] for v in g],context='VERTS')
    print('KZ_GLOVE_TOPO',len(out.verts),len(out.faces),'connected',len(groups[0]),'removed island sizes',[len(g) for g in groups[1:]],'nonmanifold',sum(not e.is_manifold for e in out.edges),flush=True)
    assert all(e.is_manifold for e in out.edges)
    return out

def firstglove(s,idle=False):
    b=bmesh.new(); palm(b,[(-.037,-s*.005,0,.018,.026),(-.019,-s*.006,0,.022,.030),(0,-s*.010,0,.022,.034),(.019,-s*.014,0,.022,.037),(.039,-s*.014,.001,.020,.041),(.053,-s*.014,.002,.018,.039),(.061,-s*.014,.002,.014,.034)])
    for i,z in enumerate((-.029,-.010,.010,.030)):
        # little finger shorter, middle longest; stepped knuckle heights and tapered distal phalanges
        k=(.82,.93,1.,.89)[i]; zr=z+(.002 if i in (0,3) else 0)
        P=[(.043,-s*.020,zr),(.055,-s*.025,zr),(.049+.031*k,-s*.017,zr+.001),(.050+.030*k,s*.007,zr),(.069,s*.023,zr-.002),(.038 if idle else .054,s*(.010 if idle else .022),zr-.004)]
        if idle: P=[(x if j<2 else .044+(x-.044)*.76,y,z0) for j,(x,y,z0) in enumerate(P)]
        sweep(b,P,(0,0,1),(.0109,.0116,.0118,.0108)[i],(.0080,.0088,.0091,.0081)[i])
    # Thenar pad blended into palm; thumb crosses diagonally and tucks naturally under the index.
    sweep(b,[(.001,s*.005,.021),(.013,s*.020,.030),(.026,s*.032,.035),(.045,s*.035,.027),(.058 if not idle else .049,s*.019,.014)],(0,0,1),.0118,.0118)
    # The game uses elbow-derived hand rotation, while the actual tool can tilt inside the grip.
    # Fill the concealed center of the grasp so a dark, misaligned cylindrical hole never appears.
    # Outer finger pads and the thumb remain independently sculpted; the shaft is enclosed visually.
    palm(b,[(.025,s*.002,0,.017,.029),(.043,s*.009,0,.017,.037),(.057,s*.011,0,.015,.037),(.069 if not idle else .061,s*.007,0,.011,.029)])
    return sculpt(b,None)
def leather(p):
    # quiet warm brown, no bright yellow skin and no separate black seam rods
    a=.93+.07*(.5+.5*sin(p.x*71+p.z*31));return (LEDER[0]*a,LEDER[1]*a,LEDER[2]*a,1)
def handview(s,idle=False):
    m=M(); m.dreh([(.0,-.96),(.063,-.96),(.061,-.72),(.056,-.47),(.050,-.28),(.047,-.15),(.050,-.124),(.045,-.104)],HEMD,24)
    m.bm.transform(Matrix.Rotation(pi/2,4,'Y'));m.zyl((-.105,0,0),.043,.042,BUND,'X',r2=.040,seg=22,bev=.004)
    m.zyl((-.057,0,0),.036,.084,LEDERD,'X',r2=.031,seg=24,bev=.006);m.ring((-.093,0,0),.037,.0018,NAHT,'X',seg=26)
    m.add(firstglove(s,idle),leather,0,None,80); return m
for s,n,idle in ((1,'R',False),(-1,'L',False),(-1,'LIdle',True)): fertig('SM_F_SculptHand'+n,handview(s,idle))

def bench(s):
    b=bmesh.new(); palm(b,[(-.14,0,0,.018,.025),(-.115,0,0,.022,.030),(-.094,0,.004,.024,.039),(-.071,0,.001,.033,.043),(-.052,0,0,.040,.043),(-.038,0,0,.034,.039),(-.030,0,0,.024,.031)],'Y')
    for i,y in enumerate((-.029,-.010,.010,.030)):
        # Curled fingers follow the bar, but have flattened, tapering pads rather than full rings.
        r=.0475; angles=[210,245,285,325,365,405,445,480,515,535]; pts=[(r*cos(a*pi/180),y+.001*sin(a*pi/180),r*sin(a*pi/180)) for a in angles]
        pts[0]=(-.050,y,-.021);pts[-1]=(-.053,y,.006)
        sweep(b,pts,(0,1,0),(.0092,.0100,.0101,.0093)[i],.010)
    sweep(b,[(-.105,s*.018,.017),(-.075,s*.038,.026),(-.050,s*.048,.038),(-.017,s*.045,.048),(.006,s*.032,.046)],(0,1,0),.012,.012)
    m=M();m.add(sculpt(b,((0,0,0),'Y',.0378)),leather,0,None,80)
    m.zyl((-.126,0,0),.031,.038,LEDERD,'X',r2=.034,seg=22,bev=.004);m.ring((-.142,0,0),.031,.0018,NAHT,'X',seg=24);return m
for s,n in ((1,'R'),(-1,'L')): fertig('SM_F_SculptBenchGrip'+n,bench(s))

# Check and export only five new assets.
for o in L:
    bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
    bpy.ops.export_scene.fbx(filepath=OUT+o.name+'.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',bake_anim=False,colors_type='SRGB')
    print('KZ_SCULPT_EXPORT',o.name,len(o.data.vertices),len(o.data.polygons),flush=True)
print('KZ_SCULPT_COMPLETE',flush=True)
# Quick workbench comparison: camera close enough to inspect fingers and silhouettes at real scale.
sc=bpy.context.scene; sc.render.engine='BLENDER_WORKBENCH'; sc.display.shading.light='STUDIO'; sc.display.shading.studiolight_rotate_z=.45;sc.display.shading.color_type='VERTEX';sc.display.shading.show_cavity=True;sc.display.shading.cavity_type='BOTH';sc.display.shading.curvature_ridge_factor=1.15;sc.display.shading.curvature_valley_factor=.85;sc.display.shading.background_type='WORLD';sc.world=bpy.data.worlds.new("Studio");sc.world.color=(.10,.10,.10);sc.render.resolution_x=900;sc.render.resolution_y=650;sc.render.resolution_percentage=100
for o in L:o.hide_render=True
m=M();m.zyl((.062,.012,.02),.0175,.24,HOLZ,seg=24,bev=.003);fertig('Tool_preview',m)
shaft=L[-1];shaft.hide_render=False
r=next(o for o in L if o.name=='SM_F_SculptHandR');r.hide_render=False
l=next(o for o in L if o.name=='SM_F_SculptHandLIdle');l.hide_render=False;l.location.y=.18
cam=bpy.data.objects.new('cam',bpy.data.cameras.new('cam'));sc.collection.objects.link(cam);sc.camera=cam;cam.data.type='ORTHO';cam.data.ortho_scale=.34;cam.location=(.34,-.24,.23);cam.rotation_euler=(Vector((.025,.09,0))-cam.location).to_track_quat('-Z','Y').to_euler();sc.render.filepath=ROOT+'Saved/LumenQA/SculptHandsPreview.png';bpy.ops.render.render(write_still=True)
