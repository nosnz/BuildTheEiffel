import unreal as u
root='D:/BuildTheEiffel/'
A=u.AssetToolsHelpers.get_asset_tools()
for original in ('SM_G_VTuerB','SM_G_VTuerR'):
    n=original+'L'; path='/Game/KZ/Modelle/'+n
    right=u.load_asset('/Game/KZ/Modelle/'+original)
    assert right and isinstance(right,u.StaticMesh), original
    mats=[(str(m.material_slot_name),m.material_interface) for m in right.static_materials]
    opts=u.FbxImportUI()
    for key,value in dict(import_mesh=True,import_as_skeletal=False,import_materials=False,import_textures=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items(): opts.set_editor_property(key,value)
    data=opts.static_mesh_import_data
    for key,value in dict(combine_meshes=True,vertex_color_import_option=u.VertexColorImportOption.REPLACE,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,auto_generate_collision=False,generate_lightmap_u_vs=False).items(): data.set_editor_property(key,value)
    task=u.AssetImportTask()
    for key,value in dict(filename=root+'Modelle/fbx/'+n+'.fbx',destination_path='/Game/KZ/Modelle',destination_name=n,automated=True,replace_existing=True,save=False,options=opts).items(): task.set_editor_property(key,value)
    A.import_asset_tasks([task]); assert task.imported_object_paths, n
    left=u.load_asset(path); assert left and isinstance(left,u.StaticMesh), n
    assert len(left.static_materials)==len(mats), (n,len(left.static_materials),len(mats))
    for i,slot in enumerate(left.static_materials):
        material=next((mat for name,mat in mats if name==str(slot.material_slot_name)),mats[i][1]); left.set_material(i,material)
    assert u.EditorAssetLibrary.save_loaded_asset(left,False), n
    u.log('KZ_HECKTUER_IMPORT_OK '+n+' '+str(task.imported_object_paths))
u.log('KZ_HECKTUER_IMPORT_COMPLETE')