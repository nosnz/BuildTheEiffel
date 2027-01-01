# Explicitly limited to the crane, rack-and-pinion lift and cart visual fixes.
import unreal as u
root='D:/BuildTheEiffel/'
A=u.AssetToolsHelpers.get_asset_tools()
items = [('SM_G_KranKopf','SM_G_KranKopf'),('SM_G_KranMast','SM_G_KranMast'),('SM_G_LiftRitzel','SM_G_LiftKorb'),('SM_G_LiftKorb','SM_G_LiftKorb'),('SM_G_KarrenRad','SM_G_Karren'),('SM_G_Karren','SM_G_Karren')]
for n,base in items:
    original=u.load_asset('/Game/KZ/Modelle/'+base); assert original,base
    mats=[(str(m.material_slot_name),m.material_interface) for m in original.static_materials]; assert mats,base
    opts=u.FbxImportUI()
    for key,value in dict(import_mesh=True,import_as_skeletal=False,import_materials=False,import_textures=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items(): opts.set_editor_property(key,value)
    data=opts.static_mesh_import_data
    for key,value in dict(combine_meshes=True,vertex_color_import_option=u.VertexColorImportOption.REPLACE,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,auto_generate_collision=False,generate_lightmap_u_vs=False).items(): data.set_editor_property(key,value)
    task=u.AssetImportTask()
    for key,value in dict(filename=root+'Modelle/fbx/'+n+'.fbx',destination_path='/Game/KZ/Modelle',destination_name=n,automated=True,replace_existing=True,save=False,options=opts).items(): task.set_editor_property(key,value)
    A.import_asset_tasks([task]); assert task.imported_object_paths,n
    mesh=u.load_asset('/Game/KZ/Modelle/'+n); assert isinstance(mesh,u.StaticMesh),n
    for i,slot in enumerate(mesh.static_materials):
        material=next((mat for name,mat in mats if name==str(slot.material_slot_name)),None) or mats[min(i,len(mats)-1)][1]; assert material
        mesh.set_material(i,material)
    b=mesh.get_bounding_box()
    u.log('KZ_KRAN_LIFT_KARREN_IMPORT '+n+' bounds CM '+str((b.min.x,b.min.y,b.min.z,b.max.x,b.max.y,b.max.z)))
    if n=='SM_G_KranKopf': assert b.max.x>9170, n
    if n=='SM_G_KarrenRad': assert 59<(b.max.z-b.min.z)<62, n
    if n=='SM_G_LiftRitzel': assert 26<(b.max.z-b.min.z)<30, n
    assert u.EditorAssetLibrary.save_loaded_asset(mesh,False),n
u.log('KZ_KRAN_LIFT_KARREN_IMPORT_COMPLETE')