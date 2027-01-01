# Narrow Blender export: only the two mirrored rear door assets; original doors stay untouched.
ROOT='D:/BuildTheEiffel/'
s=open(ROOT+'Modelle/ente18.py',encoding='utf8').read()
exec(s[:s.index('def haut(')])
W1,W2=hx('F0F0F0'),hx('C4C4C4')
a=s.index('def tuer('); b=s.index('m=M() # ein Rad',a)
exec(s[a:b])
objects={o.name:o for o in L}
for n in ('SM_G_VTuerB','SM_G_VTuerR'):
    right=objects[n]; left=objects[n+'L']; assert len(right.data.vertices)==len(left.data.vertices) and len(right.data.polygons)==len(left.data.polygons)
    err=max((Vector((r.co.x,-r.co.y,r.co.z))-l.co).length for r,l in zip(right.data.vertices,left.data.vertices))
    assert err<1e-5, (n,err)
    right.data.update(); left.data.update()
    errn=max((Vector((r.normal.x,-r.normal.y,r.normal.z))-l.normal).length for r,l in zip(right.data.polygons,left.data.polygons))
    assert errn<1e-4, (n,errn)
    bpy.ops.object.select_all(action='DESELECT'); left.select_set(True); bpy.context.view_layer.objects.active=left
    bpy.ops.export_scene.fbx(filepath=OUT+left.name+'.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',bake_anim=False,colors_type='SRGB')
    print('KZ_HECKTUER_EXPORT',left.name,len(left.data.vertices),'mirror-error',err,'normal-error',errn)