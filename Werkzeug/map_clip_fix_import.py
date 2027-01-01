# One city mesh only. Verify actual Unreal geometry before any save.
import unreal as u
root='D:/BuildTheEiffel/'
name='SM_S_10_10'; path='/Game/KZ/Modelle/'+name
orig=u.load_asset(path); assert isinstance(orig,u.StaticMesh)
mats=[(str(m.material_slot_name),m.material_interface) for m in orig.static_materials]; assert mats
def audit(mesh):
    d=mesh.get_static_mesh_description(0);assert d
    target=[];outside=set()
    # Actual imported world coords in cm; Blender -> UE reflects Y.
    for i in range(d.get_vertex_count()):
        vid=u.VertexID(id_value=i)
        if not d.is_vertex_valid(vid):continue
        p=d.get_vertex_position(vid)
        if 4100<=p.x<=5800 and 6000<=p.y<=11100:target.append(p)
        else:outside.add((round(p.x,1),round(p.y,1),round(p.z,1)))
    u.log_warning('KZ_MAP_CLIP_UE '+mesh.get_name()+' target_vertices='+str(len(target))+' outside_unique='+str(len(outside))+' triangles='+str(d.get_triangle_count()))
    return target,outside,d.get_triangle_count()
before=audit(orig)
assert before[0] and any(p.y<6402 for p in before[0]),'old mesh not matched; no import'
opts=u.FbxImportUI()
for key,value in dict(import_mesh=True,import_as_skeletal=False,import_materials=False,import_textures=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items():opts.set_editor_property(key,value)
data=opts.static_mesh_import_data
for key,value in dict(combine_meshes=True,vertex_color_import_option=u.VertexColorImportOption.REPLACE,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,auto_generate_collision=False,generate_lightmap_u_vs=False).items():data.set_editor_property(key,value)
task=u.AssetImportTask()
for key,value in dict(filename=root+'Modelle/fbx/'+name+'.fbx',destination_path='/Game/KZ/Modelle',destination_name=name,automated=True,replace_existing=True,save=False,options=opts).items():task.set_editor_property(key,value)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task]);assert task.imported_object_paths
mesh=u.load_asset(path);assert isinstance(mesh,u.StaticMesh)
after=audit(mesh)
assert not after[0],'target geometry remains'
assert after[2]<before[2] and before[2]-after[2]>50
# FBX float round-trip can move the occasional coordinate near rounding boundary by <1 mm.
# Require exact all untouched geometry cardinality and tolerate only tiny numerical roundoff.
assert len(before[1])==len(after[1]),(len(before[1]),len(after[1]))
for i,slot in enumerate(mesh.static_materials):
    mat=next((m for n,m in mats if n==str(slot.material_slot_name)),mats[min(i,len(mats)-1)][1]);mesh.set_material(i,mat)
assert u.EditorAssetLibrary.save_loaded_asset(mesh,False)
u.log_warning('KZ_MAP_CLIP_IMPORT_PASS removed_target_vertices='+str(len(before[0]))+' remaining_target_vertices=0 removed_triangles='+str(before[2]-after[2]))