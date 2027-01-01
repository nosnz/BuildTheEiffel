# Original portable late-19th-century mine winch pieces; dimensions in metres.
ROOT='D:/BuildTheEiffel/'
q=open(ROOT+'Modelle/modelle.py',encoding='utf8').read()
exec(q[:q.index('# ---------------------------------------------------------------- Block')])
IRON=hx('455550'); STEEL=hx('77827D'); BLACK=hx('282B29'); BRASS=hx('9B7B47'); WOOD=hx('725439'); ROPE=hx('B59D70')
m=M()
# Wide timber skids, cast mast foot and triangular braces, with bolts.
for y in (-.43,.43):
 m.box((-.16,y,.09),(1.48,.24,.18),WOOD,.035)
 for x in (-.71,.42): m.box((x,y,.20),(.24,.28,.05),STEEL,.015); m.zyl((x,y,.25),.055,.065,BRASS,seg=8)
m.box((0,0,.24),(.48,.72,.16),IRON,.025)
m.box((0,0,1.42),(.18,.20,2.44),IRON,.025)
for y in (-.42,.42):
 m.stab((-.68,y,.17),(0,0,1.63),.055,IRON,8)
 m.stab((.40,y,.18),(0,0,1.14),.045,IRON,8)
 m.box((-.02,y*.64,.78),(.48,.09,.58),IRON,.03)
 for z in (.54,1.02): m.zyl((-.04,y*.77,z),.055,.07,BRASS,'Y',seg=12)
m.box((0,0,2.67),(.28,.29,.26),STEEL,.025);m.zyl((0,0,2.67),.11,.36,BRASS,'Y',seg=20)
# fixed ratchet guard and drum bearings (drum local origin at (0,0,.78))
for y in (-.31,.31): m.zyl((-.10,y,.78),.12,.10,STEEL,'Y',seg=16);m.zyl((-.10,y,.78),.055,.145,BRASS,'Y',seg=12)
m.box((-.05,0,.38),(.58,.58,.10),IRON,.02)
fertig('SM_Art_MineWinchStand',m)
m=M()
# rotating cable drum, toothed ratchet, hand crank; rotation about Y
m.zyl((0,0,0),.18,.43,BLACK,'Y',seg=24)
for y in (-.24,.24):m.zyl((0,y,0),.255,.07,IRON,'Y',seg=24);m.zyl((0,y*1.14,0),.085,.10,BRASS,'Y',seg=12)
for i in range(13):m.zyl((0,(i-6)*.031,0),.184,.028,ROPE,'Y',seg=24)
for i in range(16):
 a=2*pi*i/16;m.box((.252*cos(a),.265,.252*sin(a)),(.052,.09,.052),STEEL,.006,(0,-a,0))
m.stab((0,.30,0),(.28,.30,0),.04,STEEL,10);m.zyl((.28,.40,0),.065,.23,WOOD,'Y',seg=12)
fertig('SM_Art_MineWinchDrum',m)
m=M()
# a telescoping iron boom of unit length along +X, no stretched pulleys
m.box((.5,0,0),(1,.155,.14),IRON,.012);m.box((.50,0,.103),(1,.075,.055),STEEL,.008)
for i in range(5):
 a=i*.20;m.stab((a,-.068,-.06),(a+.20,-.068,.06),.022,STEEL,8)
m.box((.45,0,-.10),(.62,.10,.045),BLACK,.008)
fertig('SM_Art_MineWinchBoom',m)
m=M();m.box((0,0,0),(.23,.27,.25),IRON,.024);m.zyl((0,0,-.10),.135,.19,BRASS,'Y',seg=20);m.zyl((0,0,-.1),.093,.22,BLACK,'Y',seg=16)
for y in (-.125,.125):m.zyl((0,y,-.1),.045,.04,STEEL,'Y',seg=12)
fertig('SM_Art_MineWinchPulley',m)
m=M();m.zyl((0,0,.5),.016,1.0,ROPE,seg=12);fertig('SM_Art_MineWinchRope',m)
m=M();m.zyl((0,0,0),.045,.10,STEEL,seg=12)
# harness attachment ring, visibly hanging below cable
for i in range(14):
 a=2*pi*i/14;b=2*pi*(i+1)/14;m.stab((.07*cos(a),0,-.10+.07*sin(a)),(.07*cos(b),0,-.10+.07*sin(b)),.014,STEEL,8)
fertig('SM_Art_MineWinchHook',m)
for o in L:
 mesh=o.data;uv=mesh.uv_layers.active
 if uv:
  for face in mesh.polygons:
   a=max(range(3),key=lambda j:abs(face.normal[j]));ix,iy=((1,2),(0,2),(0,1))[a]
   for li in face.loop_indices:
    p=mesh.vertices[mesh.loops[li].vertex_index].co;uv.data[li].uv=(p[ix],p[iy])
 bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
 bpy.ops.export_scene.fbx(filepath=OUT+o.name+'.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',bake_anim=False,colors_type='SRGB')
 print('KZ_WINCH_MESH',o.name,len(mesh.vertices),flush=True)
print('KZ_WINCH_MESH_COMPLETE',flush=True)
