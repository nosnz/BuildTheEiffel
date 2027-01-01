# Execute deterministic model sequence only through the forge, then save precisely two mesh FBXs.
ROOT='D:/BuildTheEiffel/'
s=open(ROOT+'Modelle/fein.py',encoding='utf-8-sig').read()
exec(s[:s.index('# ---------------------------------------------------------------- Werkbank, vorn = -Y')])
for name in ('SM_WF0','SM_G_Esse'):
    o=next(o for o in L if o.name==name)
    bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
    bpy.ops.export_scene.fbx(filepath=OUT+o.name+'.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',bake_anim=False,colors_type='SRGB')
    print('KZ_OFEN_EXPORT',name,len(o.data.vertices),len(o.data.polygons),flush=True)