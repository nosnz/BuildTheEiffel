# Only this isolated revised canopy is imported. Preserve its existing material slots.
import unreal as u
root='D:/BuildTheEiffel/'; name='SM_Art_WorkCanopy'; path='/Game/KZ/Modelle/'+name
orig=u.load_asset(path); assert orig and isinstance(orig,u.StaticMesh)
def supports(mesh):
    d=mesh.get_static_mesh_description(0)
    assert d,'no MeshDescription'
    vs=[]
    for i in range(d.get_vertex_count()):
        vid=u.VertexID(id_value=i)
        if d.is_vertex_valid(vid):vs.append(d.get_vertex_position(vid))
    assert len(vs)>100,('unreadable mesh',len(vs))
    counts={(x,y):sum(abs(v.x-x)<22 and abs(v.y-y)<22 and 10<v.z<315 for v in vs) for y in (-270,270) for x in (-420,0,420)}
    u.log_warning('KZ_WORKCANOPY_SUPPORTS '+str(counts))
    return counts
old=supports(orig)
assert old[(0,-270)]>0 and old[(0,270)]==0,('previous asset polarity unexpected',old)
mats=[(str(m.material_slot_name),m.material_interface) for m in orig.static_materials]
assert mats
opts=u.FbxImportUI()
for key,value in dict(import_mesh=True,import_as_skeletal=False,import_materials=False,import_textures=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items(): opts.set_editor_property(key,value)
data=opts.static_mesh_import_data
for key,value in dict(combine_meshes=True,vertex_color_import_option=u.VertexColorImportOption.REPLACE,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,auto_generate_collision=False,generate_lightmap_u_vs=False).items(): data.set_editor_property(key,value)
task=u.AssetImportTask()
for key,value in dict(filename=root+'Modelle/fbx/'+name+'.fbx',destination_path='/Game/KZ/Modelle',destination_name=name,automated=True,replace_existing=True,save=False,options=opts).items(): task.set_editor_property(key,value)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task]); assert task.imported_object_paths,name
mesh=u.load_asset(path); assert mesh and isinstance(mesh,u.StaticMesh)
new=supports(mesh)
assert new[(0,-270)]==0 and all(n>0 for p,n in new.items() if p!=(0,-270)),('corrected UE supports mismatch',new)
for i,slot in enumerate(mesh.static_materials):
    mat=next((m for n,m in mats if n==str(slot.material_slot_name)),mats[min(i,len(mats)-1)][1]);mesh.set_material(i,mat)
assert u.EditorAssetLibrary.save_loaded_asset(mesh,False),name
u.log('KZ_WORKCANOPY_OPEN_FRONT_IMPORT_OK '+str(task.imported_object_paths))
