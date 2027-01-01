# Rounded mittens: intentionally no individual digits. Retain the slender sleeves.
ROOT='D:/BuildTheEiffel/'
q=open(ROOT+'Modelle/modelle.py',encoding='utf8').read(); exec(q[:q.index('# ---------------------------------------------------------------- Block')])
LEDER=hx('A87C52'); LEDERD=hx('87613F'); NAHT=hx('785536'); HEMD=hx('D8D2BD'); BUND=hx('B1AA96')
def handview(s,idle=False):
    m=M();m.dreh([(.0,-.96),(.063,-.96),(.061,-.72),(.056,-.47),(.050,-.28),(.047,-.15),(.050,-.124),(.045,-.104)],HEMD,24)
    m.bm.transform(Matrix.Rotation(pi/2,4,'Y'));m.zyl((-.105,0,0),.043,.042,BUND,'X',r2=.040,seg=22,bev=.004)
    m.zyl((-.057,0,0),.036,.084,LEDERD,'X',r2=.031,seg=24,bev=.006);m.ring((-.093,0,0),.037,.0018,NAHT,'X',seg=26)
    m.ball((.026 if idle else .032,0,.001),.048,LEDER,(1.13 if idle else 1.24,.88,.90),4)
    return m
for s,n,idle in ((1,'R',False),(-1,'L',False),(-1,'LIdle',True)): fertig('SM_F_MittHand'+n,handview(s,idle))
def bench(s):
    m=M();m.ball((-.032,0,0),.062,LEDER,(1.4,.78,.85),4)
    m.zyl((-.126,0,0),.031,.038,LEDERD,'X',r2=.034,seg=22,bev=.004);m.ring((-.142,0,0),.031,.0018,NAHT,'X',seg=24);return m
for s,n in ((1,'R'),(-1,'L')): fertig('SM_F_MittBenchGrip'+n,bench(s))
for o in L:
    bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
    bpy.ops.export_scene.fbx(filepath=OUT+o.name+'.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',bake_anim=False,colors_type='SRGB')
    print('KZ_MITT_EXPORT',o.name,len(o.data.vertices),len(o.data.polygons),flush=True)