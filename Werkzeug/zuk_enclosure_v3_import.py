# Narrow mesh-only reimport of the verified versioned v3 interior enclosure.
import unreal as u
from pathlib import Path
A=u.AssetToolsHelpers.get_asset_tools(); Z='/Game/KZ/Zuk'; M='/Game/KZ/Modelle'
F=Path('D:/BuildTheEiffel/Modelle/vendor_zuk/fbx_v3')
def prop(o,**kw):
 for k,v in kw.items(): o.set_editor_property(k,v)
for n in ('SM_Zuk_Interior','SM_Zuk_Complete'):
 old=u.load_asset(M+'/'+n); assert isinstance(old,u.StaticMesh), n
 materials={str(m.material_slot_name):m.material_interface for m in old.static_materials}
 opts=u.FbxImportUI(); prop(opts,import_mesh=True,import_as_skeletal=False,import_materials=False,import_textures=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH)
 prop(opts.static_mesh_import_data,combine_meshes=True,vertex_color_import_option=u.VertexColorImportOption.REPLACE,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,auto_generate_collision=False,generate_lightmap_u_vs=False)
 t=u.AssetImportTask();prop(t,filename=str(F/(n+'.fbx')),destination_path=M,destination_name=n,automated=True,replace_existing=True,save=False,options=opts)
 A.import_asset_tasks([t]);assert t.imported_object_paths,n
 mesh=u.load_asset(M+'/'+n);assert isinstance(mesh,u.StaticMesh),n
 for i,slot in enumerate(mesh.static_materials):
  key=str(slot.material_slot_name); mat=materials.get(key)
  if not mat: mat=u.load_asset(Z+'/M_'+key)
  if not mat:
   mat=next((v for k,v in materials.items() if key.startswith(k)),None)
  assert mat,(n,key);mesh.set_material(i,mat)
 assert u.EditorAssetLibrary.save_loaded_asset(mesh,False),n
 u.log_warning('KZ_ZUK_V3_MESH_PASS '+n+' bounds='+str(mesh.get_bounding_box()))
u.log_warning('KZ_ZUK_V3_IMPORT_PASS')
