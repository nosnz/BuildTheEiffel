# Liest Modelle neu ein und behaelt deren bisherige Stoffe. KZNETZE im Skript: Namen mit Komma
import unreal as u,os,traceback
root='D:/BuildTheEiffel/'; A=u.AssetToolsHelpers.get_asset_tools()
N=open(root+'Saved/V19/netze.txt').read().split()
for n in N:
    alt=u.load_asset('/Game/KZ/Modelle/'+n); assert alt,n
    mats=[(str(m.material_slot_name),m.material_interface) for m in alt.static_materials]
    o=u.FbxImportUI()
    for k,v in dict(import_mesh=True,import_as_skeletal=False,import_materials=False,import_textures=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items(): o.set_editor_property(k,v)
    d=o.static_mesh_import_data
    for k,v in dict(combine_meshes=True,vertex_color_import_option=u.VertexColorImportOption.REPLACE,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,auto_generate_collision=False,generate_lightmap_u_vs=False).items(): d.set_editor_property(k,v)
    t=u.AssetImportTask()
    for k,v in dict(filename=root+'Modelle/fbx/'+n+'.fbx',destination_path='/Game/KZ/Modelle',destination_name=n,automated=True,replace_existing=True,save=False,options=o).items(): t.set_editor_property(k,v)
    A.import_asset_tasks([t]); assert t.imported_object_paths,n
    me=u.load_asset('/Game/KZ/Modelle/'+n)
    for i,s in enumerate(me.static_materials): me.set_material(i,next((x for y,x in mats if y==str(s.material_slot_name)),None) or mats[min(i,len(mats)-1)][1])
    assert u.EditorAssetLibrary.save_loaded_asset(me,False),n; b=me.get_bounding_box(); e=b.max-b.min
    u.log('KZ_NETZ_OK %s %s %s'%(n,(round(e.x),round(e.y),round(e.z)),[x.material_interface.get_name() for x in me.static_materials]))
u.log('KZ_NETZE_FERTIG')
