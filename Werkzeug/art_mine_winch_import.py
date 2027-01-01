
import unreal as u
root='D:/BuildTheEiffel/'
A=u.AssetToolsHelpers.get_asset_tools()
orig=u.load_asset('/Game/KZ/Modelle/SM_G_LiftKorb'); assert orig
oldmats=[(str(m.material_slot_name),m.material_interface) for m in orig.static_materials]
for part in ['Stand','Drum','Boom','Pulley','Rope','Hook']:
    n='SM_Art_MineWinch'+part
    opts=u.FbxImportUI()
    for key,value in dict(import_mesh=True,import_as_skeletal=False,import_materials=False,import_textures=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items(): opts.set_editor_property(key,value)
    data=opts.static_mesh_import_data
    for key,value in dict(combine_meshes=True,vertex_color_import_option=u.VertexColorImportOption.REPLACE,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,auto_generate_collision=False,generate_lightmap_u_vs=False).items(): data.set_editor_property(key,value)
    task=u.AssetImportTask()
    for key,value in dict(filename=root+'Modelle/fbx/'+n+'.fbx',destination_path='/Game/KZ/Modelle',destination_name=n,automated=True,replace_existing=True,save=False,options=opts).items(): task.set_editor_property(key,value)
    A.import_asset_tasks([task]); assert task.imported_object_paths,n
    mesh=u.load_asset('/Game/KZ/Modelle/'+n); assert isinstance(mesh,u.StaticMesh),n
    for i,slot in enumerate(mesh.static_materials):
        material=next((mat for name,mat in oldmats if name==str(slot.material_slot_name)),None) or oldmats[0][1]
        assert material
        mesh.set_material(i,material)
    assert u.EditorAssetLibrary.save_loaded_asset(mesh,False),n
    b=mesh.get_bounding_box()
    ext=b.max-b.min
    u.log('KZ_WINCH_IMPORT_OK '+n+' bounds_CM '+str((ext.x,ext.y,ext.z)))
u.log('KZ_WINCH_IMPORT_COMPLETE')



