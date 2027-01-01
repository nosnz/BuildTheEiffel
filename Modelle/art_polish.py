# Narrow second-pass: original adult montage worker and period treadmill console.
ROOT='D:/BuildTheEiffel/'
s=open(ROOT+'Modelle/art_figuren.py',encoding='utf8').read()
exec(s[:s.index('# Training grip')]) # Only new model definitions, never exports or modifies their assets.
# Full single-mesh worker used by the montage instance renderer.
# Human proportions and existing period work clothes; stable feet, arms reach forward.
m=M(); mensch(m)
def combine(target,part,T):
    part.bm.transform(T); part.bm.normal_update(); me=bpy.data.meshes.new('combine');part.bm.to_mesh(me);target.bm.from_mesh(me);bpy.data.meshes.remove(me);part.bm.free()
g=M(); halstuch(g)
for face in g.bm.faces:
    for l in face.loops: l[g.c]=hx('9F4937')
combine(m,g,Matrix())
for side in(-1,1):
    g=M(); menscharm(g,side); combine(m,g,lage((0,side*.23,1.20),(side*.08,-1.10-(.13 if side>0 else 0),0)))
    g=M(); bein(g); g.bm.transform(Matrix.Diagonal((.90,.84,1,1))); combine(m,g,lage((0,side*.105,.80),(0,side*.025,0)))
fertig('SM_F_ArtGanz',m)
# Dark painted iron, a believable belt and analog controls rather than a glowing plastic panel.
IRON=hx('414D4D'); EDGE=hx('667675'); CAST=hx('424549'); GUMMI=hx('25282A'); HOLZ=hx('917149'); CREAM=hx('E3D8BD'); MESS=hx('A48D57'); RED=hx('8F4737'); WHITE=hx('D8CEB2')
m=M(); m.box((0,0,.05),(3.2,2.4,.1),CAST,.018)
# same belt dimensions and exact original slat-top height: root animation remains unchanged
m.box((-.1,0,.26),(2.1,.9,.16),IRON,.045); m.box((-.1,0,.35),(2.0,.66,.03),GUMMI,.005)
for side in(-1,1):
    y=side*.42; m.box((-.1,y,.37),(2.1,.13,.06),EDGE,.016); m.box((-.1,y,.405),(1.94,.075,.015),CAST,.004)
    m.stab((-.95,side*.44,.30),(-1.15,side*.44,1.35),.039,IRON,18); m.stab((-1.10,side*.44,1.12),(-.35,side*.44,1.00),.037,HOLZ,18)
    m.ring((-1.1,side*.44,1.12),.040,.006,MESS,'X',seg=20)
    m.box((-.92,y,.24),(.2,.15,.13),CAST,.02); m.box((.82,y,.24),(.2,.15,.13),CAST,.02)
# Smaller rounded dark-console fascia, facing local +X (player side), visible physical controls.
m.box((-1.155,0,1.40),(.15,.80,.36),IRON,.045); m.box((-1.070,0,1.40),(.026,.72,.28),CAST,.016)
for y in(-.20,.20):
    m.zyl((-1.050,y,1.415),.102,.045,MESS,'X',seg=32,bev=.008)
    m.zyl((-1.020,y,1.415),.083,.019,CREAM,'X',seg=32,bev=.002)
    for i in range(9):
        a=(i/8*1.65-.825)*pi; m.stab((-1.006,y+sin(a)*.060,1.415+cos(a)*.060),(-1.006,y+sin(a)*.073,1.415+cos(a)*.073),.003,CAST,6)
    m.stab((-1.005,y,1.415),(-1.005,y-.047,1.451),.004,RED,6);m.ball((-1.001,y,1.415),.008,CAST,sub=2)
m.zyl((-1.030,0,1.36),.033,.035,RED,'X',seg=18,bev=.007);m.zyl((-1.028,0,1.46),.026,.028,MESS,'X',seg=18,bev=.005)
fertig('SM_Art_Lauf',m)
for o in L:
    if o.name not in ('SM_F_ArtGanz','SM_Art_Lauf'): continue
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
    bpy.ops.export_scene.fbx(filepath=OUT+o.name+'.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',bake_anim=False,colors_type='SRGB')
    print('KZ_ART_POLISH',o.name,len(o.data.vertices),len(o.data.polygons),flush=True)
print('KZ_ART_POLISH_COMPLETE',flush=True)
