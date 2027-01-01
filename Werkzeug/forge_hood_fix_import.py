# Single verified forge asset import; keep original materials, leave other assets untouched.
import unreal as u, math
root='D:/BuildTheEiffel/'; name='SM_G_Esse'; path='/Game/KZ/Modelle/'+name
orig=u.load_asset(path); assert orig and isinstance(orig,u.StaticMesh)
mats=[(str(m.material_slot_name),m.material_interface) for m in orig.static_materials]; assert mats

def audit(mesh):
    d=mesh.get_static_mesh_description(0); assert d
    rings=[(r/math.sqrt(2)*100,z*100) for r,z in ((1.58,2.125),(.34,3.075),(.275,3.075),(1.515,2.125))]
    verts={}; counts=[0]*4
    for i in range(d.get_vertex_count()):
        vid=u.VertexID(id_value=i)
        if not d.is_vertex_valid(vid):continue
        p=d.get_vertex_position(vid)
        for n,(xy,z) in enumerate(rings):
            if abs(abs(p.x)-xy)<.4 and abs(abs(p.y)-xy)<.4 and abs(p.z-z)<.4: verts[i]=(n,p); counts[n]+=1; break
    faces={'outer':0,'inner':0,'rim':0}; normals={'outer':[],'inner':[]}
    tris={int(t.get_editor_property("id_value")):t for i in verts for t in d.get_vertex_connected_triangles(u.VertexID(id_value=i))}
    u.log_warning("KZ_FORGE_HOOD_DEBUG verts="+str(list(verts.keys()))+" triangles="+str(len(tris))+" total="+str(d.get_triangle_count()))
    for i,tid in tris.items():
        if not d.is_triangle_valid(tid):continue
        ids=[int(v.get_editor_property('id_value')) for v in d.get_triangle_vertices(tid)][-3:]
        if len(ids)!=3 or not all(v in verts for v in ids):
            u.log_warning("KZ_FORGE_HOOD_DEBUG triangle "+str(i)+" idx "+str(ids));continue
        tags={verts[v][0] for v in ids}; key='outer' if tags=={0,1} else 'inner' if tags=={2,3} else 'rim'
        faces[key]+=1
        if key!='rim':
            a,b,c=[verts[v][1] for v in ids]; ab=(b.x-a.x,b.y-a.y,b.z-a.z);ac=(c.x-a.x,c.y-a.y,c.z-a.z)
            n=ab[0]*ac[1]-ab[1]*ac[0]; normals[key].append(n)
    u.log_warning('KZ_FORGE_HOOD_UE rings='+str(counts)+' triangles='+str(faces)+' nz='+str({k:[min(v),max(v)] if v else [] for k,v in normals.items()}))
    return counts, faces, normals
old=audit(orig); assert old[1]['outer']>=8 and old[1]['inner']==0,old
opts=u.FbxImportUI()
for key,value in dict(import_mesh=True,import_as_skeletal=False,import_materials=False,import_textures=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items():opts.set_editor_property(key,value)
data=opts.static_mesh_import_data
for key,value in dict(combine_meshes=True,vertex_color_import_option=u.VertexColorImportOption.REPLACE,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,auto_generate_collision=False,generate_lightmap_u_vs=False).items():data.set_editor_property(key,value)
task=u.AssetImportTask()
for key,value in dict(filename=root+'Modelle/fbx/'+name+'.fbx',destination_path='/Game/KZ/Modelle',destination_name=name,automated=True,replace_existing=True,save=False,options=opts).items():task.set_editor_property(key,value)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task]);assert task.imported_object_paths,name
mesh=u.load_asset(path);assert mesh and isinstance(mesh,u.StaticMesh)
counts,faces,normals=audit(mesh)
assert all(c>=4 for c in counts) and faces['outer']==8 and faces['inner']==8 and faces['rim']==16,(counts,faces)
assert min(normals['outer'])*max(normals['inner'])<0 and max(normals['outer'])*min(normals['inner'])<0,normals
for i,slot in enumerate(mesh.static_materials):
    mat=next((m for n,m in mats if n==str(slot.material_slot_name)),mats[min(i,len(mats)-1)][1]);mesh.set_material(i,mat)
assert u.EditorAssetLibrary.save_loaded_asset(mesh,False),name
u.log_warning('KZ_FORGE_HOOD_IMPORT_OK '+str(task.imported_object_paths))