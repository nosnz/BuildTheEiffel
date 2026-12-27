import bpy,bmesh
exec(open('D:/BuildTheEiffel/Modelle/modelle.py',encoding='utf8').read().split('class M:')[0]); L=[]
bpy.ops.import_scene.fbx(filepath=OUT+'SM_G_VEnte.fbx',colors_type='SRGB'); E=[o for o in bpy.context.selected_objects if o.type=='MESH'][0]; E.data.transform(E.matrix_world); E.matrix_world=Matrix(); at=E.data.color_attributes[0].name
e1,e2=hx('8FA9A6'),hx('6F8C8A'); nah=lambda a,b: max(abs(a[i]-b[i]) for i in range(3))<.03
for name,blech in(('SM_G_VBlech',True),('SM_G_VRest',False)):
    b=bmesh.new(); b.from_mesh(E.data); c=b.loops.layers.color[at]; ist=lambda f: nah(f.loops[0][c],e1) or nah(f.loops[0][c],e2)
    if blech: print('FARBEN',sorted({tuple(round(x,2) for x in f.loops[0][c][:3]) for f in b.faces})[:12],[round(x,2) for x in e1])
    bmesh.ops.delete(b,geom=[f for f in b.faces if ist(f)!=blech],context='FACES')
    if blech:
        for f in b.faces:
            v=(.97,)*3+(1,) if nah(f.loops[0][c],e1) else (.78,)*3+(1,)
            for l in f.loops: l[c]=v
    me=bpy.data.meshes.new(name); [me.materials.append(x) for x in E.data.materials]; b.to_mesh(me); me.color_attributes.active_color_index=0; me.color_attributes.render_color_index=0; o=bpy.data.objects.new(name,me); bpy.context.scene.collection.objects.link(o); L.append(o); print('LACK',name,len(me.polygons))
for o in L:
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
    bpy.ops.export_scene.fbx(filepath=OUT+o.name+'.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',bake_anim=False,colors_type='SRGB')
