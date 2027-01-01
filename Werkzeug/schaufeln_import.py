import os, unreal as u
root='D:/BuildTheEiffel/'
A=u.AssetToolsHelpers.get_asset_tools()
for n in ('SM_Z_S','SM_Z_S1','SM_Z_S2','SM_Z_S3'):
    path='/Game/KZ/Modelle/'+n
    old=u.load_asset(path)
    assert old, path
    mats=[(str(m.material_slot_name),m.material_interface) for m in old.static_materials]
    opts=u.FbxImportUI()
    for key,value in dict(import_mesh=True,import_as_skeletal=False,import_materials=False,import_textures=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items(): opts.set_editor_property(key,value)
    data=opts.static_mesh_import_data
    for key,value in dict(combine_meshes=True,vertex_color_import_option=u.VertexColorImportOption.REPLACE,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,auto_generate_collision=False,generate_lightmap_u_vs=False).items(): data.set_editor_property(key,value)
    task=u.AssetImportTask()
    for key,value in dict(filename=root+'Modelle/fbx/'+n+'.fbx',destination_path='/Game/KZ/Modelle',destination_name=n,automated=True,replace_existing=True,save=False,options=opts).items(): task.set_editor_property(key,value)
    A.import_asset_tasks([task])
    paths=task.imported_object_paths
    assert paths, 'No imported mesh: '+n
    mesh=u.load_asset(path)
    assert mesh and isinstance(mesh,u.StaticMesh), n
    assert len(mesh.static_materials)==len(mats), (n,len(mesh.static_materials),len(mats))
    for i,slot in enumerate(mesh.static_materials):
        by_name=next((m for key,m in mats if key==str(slot.material_slot_name)),mats[i][1]); mesh.set_material(i,by_name)
    assert u.EditorAssetLibrary.save_loaded_asset(mesh,False), n
    u.log('KZ_SCHAUFEL_IMPORT_OK '+n+' '+str(paths))
u.log('KZ_SCHAUFEL_IMPORT_COMPLETE')