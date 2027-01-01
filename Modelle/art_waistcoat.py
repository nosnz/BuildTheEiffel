# Second-pass animated period worker: fitted waistcoat and muted slate trousers.
ROOT='D:/BuildTheEiffel/'
s=open(ROOT+'Modelle/art_figuren.py',encoding='utf8').read(); exec(s[:s.index('# Training grip')])
# Preserve exact original adult head and all animated shoulder, waist, hip origins.
m=M(); mensch(m)
bmesh.ops.delete(m.bm,geom=[v for v in m.bm.verts if v.co.z<1.355],context='VERTS')
VEST=hx('49534B'); VESTD=hx('35443E'); SEAM=hx('59645A'); HEMD=hx('D8D2BD'); HOSE=hx('494F58'); BELT=hx('6A4936'); STIEFEL=hx('3D3027'); GESCH=hx('A48B60')
m.zyl((0,0,1.345),.062,.116,HA,seg=20,bev=.004)
# Tailored silhouette: fitted waist, chest volume, narrower shoulder line, not a round pill.
g=M(); g.dreh([(.0,.84),(.175,.84),(.19,.89),(.182,.96),(.206,1.08),(.235,1.18),(.226,1.235),(.174,1.28),(.105,1.30),(.0,1.30)],VEST,28)
g.bm.transform(Matrix.Diagonal((.79,1,1,1))); me=bpy.data.meshes.new('vest');g.bm.to_mesh(me);m.bm.from_mesh(me);bpy.data.meshes.remove(me);g.bm.free()
# Shirt opening, lapels, buttons and back stitch are actual raised details at plausible scale.
m.box((.126,0,1.248),(.060,.15,.13),HEMD,.017)
for side in(-1,1):
    m.box((.163,side*.075,1.165),(.028,.057,.21),VESTD,.009,(side*.18,0,side*.12))
    m.box((.149,side*.110,1.011),(.021,.071,.034),SEAM,.006)
    m.stab((-.151,side*.075,.90),(-.176,side*.080,1.17),.003,SEAM,6)
for z in(.94,1.015,1.09,1.16): m.ball((.172,0,z),.009,GESCH,(.75,1,1),2)
# Leather work belt and trouser seat instead of bright sash and broad blue toy hips.
m.ball((0,0,.817),.183,HOSE,(.78,1.07,.62),3)
m.ring((0,0,.878),.181,.026,BELT,flach=.85,seg=28);m.box((.190,0,.878),(.022,.058,.044),GESCH,.008);m.box((.203,0,.878),(.009,.038,.024),BELT,.003)
m.bm.normal_update(); fertig('SM_F_ArtRumpf2',m)
m=M(); bein(m); m.bm.transform(Matrix.Diagonal((.90,.84,1,1))); m.stab((0,.078,-.07),(0,.068,-.56),.003,hx('60666A'),6); fertig('SM_F_ArtBein2',m)
for o in L:
    if o.name not in ('SM_F_ArtRumpf2','SM_F_ArtBein2'):continue
    bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
    bpy.ops.export_scene.fbx(filepath=OUT+o.name+'.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',bake_anim=False,colors_type='SRGB')
    print('KZ_ART_VEST',o.name,len(o.data.vertices),len(o.data.polygons),flush=True)
print('KZ_ART_VEST_COMPLETE',flush=True)
