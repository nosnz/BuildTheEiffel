# Narrow Blender export: the bench body and its moving barbell only.
ROOT='D:/BuildTheEiffel/'
s=open(ROOT+'Modelle/geraete.py',encoding='utf8').read()
exec(s[:s.index('m=M() # 1 m Band')])
a=s.index('m=M() # Hantelbank'); b=s.index('m=M() # Laufband',a)
exec(s[a:b])
assert {o.name for o in L}=={'SM_G_HantelBank','SM_G_HantelStange'}
for o in L:
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
    bpy.ops.export_scene.fbx(filepath=OUT+o.name+'.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',bake_anim=False,colors_type='SRGB')
    print('KZ_TRAINING_EXPORT',o.name,len(o.data.vertices),len(o.data.polygons))