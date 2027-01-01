# Execute original deterministic sequence up to forge, but export only that single asset.
ROOT='D:/BuildTheEiffel/'
s=open(ROOT+'Modelle/fein.py',encoding='utf-8-sig').read(); marker='# ---------------------------------------------------------------- Werkbank, vorn = -Y'; assert marker in s
exec(s[:s.index(marker)])
o=next(o for o in L if o.name=='SM_G_Esse')
bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
bpy.ops.export_scene.fbx(filepath=OUT+o.name+'.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',bake_anim=False,colors_type='SRGB')
print('KZ_FORGE_HOOD_EXPORT_OK',o.name,len(o.data.vertices),len(o.data.polygons),flush=True)