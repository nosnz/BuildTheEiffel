import unreal as u
root='D:/BuildTheEiffel/'
A=u.AssetToolsHelpers.get_asset_tools()
items={'SM_F_SculptHandR':'SM_F_ArtHandR','SM_F_SculptHandL':'SM_F_ArtHandL','SM_F_SculptHandLIdle':'SM_F_ArtHandL','SM_F_SculptBenchGripR':'SM_F_ArtBenchGripR','SM_F_SculptBenchGripL':'SM_F_ArtBenchGripL'}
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
        material=next((mat for name,mat in mats if name==str(slot.material_slot_name)),mats[0][1]);mesh.set_material(i,material)
    assert u.EditorAssetLibrary.save_loaded_asset(mesh,False),n
    u.log('KZ_SCULPT_IMPORT_OK '+n)
u.log('KZ_SCULPT_IMPORT_COMPLETE')
