# Refined original 2CV delivery van. Same wheel, door, cargo, hitch pivots; new silhouette/panels.
ROOT='D:/BuildTheEiffel/'
s=open(ROOT+'Modelle/ente18.py',encoding='utf8').read(); s=s[:s.index("q0=open(")]
# Shape the cab and bonnet as rounded pressed-metal forms, still preserving axle locations.
s=s.replace("[(-.42,.40),(.95,.40),(.95,.98),(.62,1.05),(.36,1.52),(.05,1.62),(-.42,1.62)],1.36,C,.05", "[(-.42,.40),(.95,.40),(.95,.82),(.85,.96),(.64,1.04),(.43,1.43),(.31,1.53),(.13,1.61),(-.08,1.64),(-.42,1.62)],1.36,C,.115")
s=s.replace("[(.55,.40),(1.60,.40),(1.70,.60),(1.63,.86),(1.25,1.02),(.55,1.08)],1.02,C,.08", "[(.55,.40),(1.52,.40),(1.64,.45),(1.70,.60),(1.67,.75),(1.57,.85),(1.35,.96),(1.06,1.015),(.55,1.07)],1.02,C,.12")
s=s.replace("for i in range(7): m.box((1.02,-.30+i*.1,1.005-.012*abs(i-3)),(.80,.028,.03),C2,.01,(0,.115,0))", "for i in range(7): m.box((1.02,-.30+i*.1,1.005-.018*abs(i-3)),(.80,.020,.022),C2,.009,(0,.115,0))")
s=s.replace("def tuer(m,C,C2): m.box((-.014,.348,1.145),(.028,.690,1.30),C,.008); m.box((-.032,.348,.80),(.012,.56,.46),C2,.01); m.box((-.032,.348,1.40),(.012,.46,.44),C2,.01)", """def tuer(m,C,C2):
    m.box((-.014,.348,1.145),(.036,.690,1.30),C,.020)
    m.box((-.035,.348,.79),(.021,.575,.49),C,.018)
    for i in range(5): m.zyl((-.051,.12+i*.113,.79),.014,.42,C2,seg=14,bev=.004)
    m.box((-.035,.348,1.40),(.018,.50,.44),C2,.018)
    m.box((-.041,.348,.51),(.015,.53,.024),C2,.007)
""")
s=s.replace("def tuer_rahmen(m): m.box((-.022,.348,1.40),(.044,.38,.36),GLAS,.012); m.box((-.045,.63,1.02),(.03,.03,.16),CHROM,.008); [m.zyl((-.02,.0,z),.022,.12,EISEN,seg=10) for z in(.65,1.6)]", """def tuer_rahmen(m):
    m.box((-.042,.348,1.40),(.035,.432,.385),DUNKEL,.026)
    m.box((-.064,.348,1.40),(.012,.388,.337),GLAS,.023)
    m.box((-.069,.348,1.525),(.010,.325,.025),hx('7D9DA8'),.005)
    m.box((-.058,.63,1.02),(.035,.040,.16),CHROM,.009)
    for z in(.65,1.6): m.zyl((-.027,.0,z),.025,.12,EISEN,seg=16); m.box((-.035,.042,z),(.028,.095,.075),CHROM,.012)
""")
s=s.replace("m.box((-1.12,s*(wb+.045),1.38),(.86,.012,.34),CREME,.004)","m.box((-1.12,s*(wb+.045),1.38),(.72,.012,.21),CREME,.012)")
s=s.replace("m.ring((0,0,0),.235,.055,GUMMI,'Y',flach=1.1,seg=40)","m.ring((0,0,0),.237,.054,GUMMI,'Y',flach=1.25,seg=54)")
# Deliberately keep the trailer old model, only replace the actual van and wheels/doors.
s=s[:s.index('m=M() # Anhaenger')]
s=s.replace("'SM_G_V", "'SM_Art_V")
exec(compile(s,'art_ente_from_original','exec'))
for o in L:
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
    bpy.ops.export_scene.fbx(filepath=OUT+o.name+'.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',bake_anim=False,colors_type='SRGB')
    print('KZ_ART_VAN',o.name,len(o.data.vertices),len(o.data.polygons),flush=True)
print('KZ_ART_VAN_COMPLETE',flush=True)
