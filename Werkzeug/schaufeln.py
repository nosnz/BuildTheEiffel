# Narrow Blender export: only the four shovel blade models, no unrelated model or thumbnail edits.
ROOT='D:/BuildTheEiffel/'
base=open(ROOT+'Modelle/fein.py',encoding='utf8').read()
exec(base[:base.index('def schraube(')])
a=base.index('def stiel(m,l,c=HOLZ):'); b=base.index('m=M(); stiel(m,.66);',a)
exec(base[a:b])
up=open(ROOT+'Modelle/grabzeug.py',encoding='utf8').read()
a=up.index('CHROM,GELB,SCHW,DIA='); b=up.index('m=M(); koerper(m,LACKR,.34,.075);',a)
exec(up[a:b])
assert {o.name for o in L}=={'SM_Z_S','SM_Z_S1','SM_Z_S2','SM_Z_S3'}, [o.name for o in L]
for o in L:
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
    bpy.ops.export_scene.fbx(filepath=OUT+o.name+'.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',bake_anim=False,colors_type='SRGB')
    print('KZ_SCHAUFEL_EXPORT',o.name,len(o.data.vertices),len(o.data.polygons))