import unreal as u
root='D:/BuildTheEiffel/'
A=u.AssetToolsHelpers.get_asset_tools()
items={}
for n in ('VBlech','VRest','VEnte','VRad','VTuerB','VTuerR','VTuerBL','VTuerRL'):items['SM_V14_'+n]='SM_Art_'+n
for side in ('','L'):
    for typ in ('B','R'):items['SM_V14_VFront'+typ+side]='SM_Art_VTuer'+typ+side
for n,old in items.items():
    orig=u.load_asset('/Game/KZ/Modelle/'+old); assert orig,old
    mats=[(str(m.material_slot_name),m.material_interface) for m in orig.static_materials]
    opts=u.FbxImportUI()
    for key,value in dict(import_mesh=True,import_as_skeletal=False,import_materials=False,import_textures=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items(): opts.set_editor_property(key,value)
    data=opts.static_mesh_import_data
    for key,value in dict(combine_meshes=True,vertex_color_import_option=u.VertexColorImportOption.REPLACE,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,auto_generate_collision=False,generate_lightmap_u_vs=False).items(): data.set_editor_property(key,value)
    task=u.AssetImportTask()
    for key,value in dict(filename=root+'Modelle/fbx/'+n+'.fbx',destination_path='/Game/KZ/Modelle',destination_name=n,automated=True,replace_existing=True,save=False,options=opts).items(): task.set_editor_property(key,value)
    A.import_asset_tasks([task]); assert task.imported_object_paths,n
    mesh=u.load_asset('/Game/KZ/Modelle/'+n); assert isinstance(mesh,u.StaticMesh),n
    for i,slot in enumerate(mesh.static_materials):
        material=next((mat for name,mat in mats if name==str(slot.material_slot_name)),None)
        if not material: material=mats[min(i,len(mats)-1)][1]
        if n.startswith('SM_Art_') and n.split('SM_Art_')[1] in ('MineGate','WaterTower','WorkCanopy'): material=u.load_asset('/Game/KZ/M_Ding')
        mesh.set_material(i,material)
    assert u.EditorAssetLibrary.save_loaded_asset(mesh,False),n
    u.log('KZ_V14_GEOM_IMPORT_OK '+n)
u.log('KZ_V14_GEOM_IMPORT_COMPLETE')
