# Execute later only under UnrealEditor-Cmd; never overwrites original game meshes.
import unreal as u,json,pathlib,re
base=pathlib.Path(r'D:\BuildTheEiffel\Modelle\ph_cc0_vendor\prepared_fbx')
manifest=json.loads((base/'prepared_manifest.json').read_text(encoding='utf-8'));assert len(manifest)==16
A=u.AssetToolsHelpers.get_asset_tools();E=u.MaterialEditingLibrary
texpath='/Game/KZ/PHTextures';matpath='/Game/KZ/PHMaterials';meshpath='/Game/KZ/Modelle'
for directory in (texpath,matpath):u.EditorAssetLibrary.make_directory(directory)
def safe(s):return re.sub(r'[^A-Za-z0-9_]','_',s)
def task(file,dest,name,options=None):
 t=u.AssetImportTask()
 for k,v in dict(filename=str(file),destination_path=dest,destination_name=name,automated=True,replace_existing=True,save=False).items():t.set_editor_property(k,v)
 if options:t.set_editor_property('options',options)
 A.import_asset_tasks([t]);assert t.imported_object_paths,(file,name)
 return u.load_asset(dest+'/'+name)
textures={};materials={}
def texture(file,kind):
 key=(file,kind)
 if key in textures:return textures[key]
 name='T_PH_'+safe(pathlib.Path(file).stem);asset=task(file,texpath,name);assert isinstance(asset,u.Texture2D)
 if kind=='diff':asset.set_editor_property('srgb',True)
 if kind=='arm':
  asset.set_editor_property('srgb',False);asset.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS)
 if kind=='normal_gl':
  asset.set_editor_property('srgb',False);asset.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP);asset.set_editor_property('flip_green_channel',True)
 asset.post_edit_change() if hasattr(asset,'post_edit_change') else None
 assert u.EditorAssetLibrary.save_loaded_asset(asset,False),name;textures[key]=asset;return asset
def material(files):
 key=files['diff']
 if key in materials:return materials[key]
 name='M_PH_'+safe(pathlib.Path(key).stem.replace('_diff_','_'))
 mat=u.load_asset(matpath+'/'+name) or A.create_asset(name,matpath,u.Material,u.MaterialFactoryNew());assert isinstance(mat,u.Material)
 E.delete_all_material_expressions(mat);mat.set_editor_property('used_with_instanced_static_meshes',True)
 for i,k in enumerate(('diff','arm','normal_gl')):
  node=E.create_material_expression(mat,u.MaterialExpressionTextureSample,-500,i*290);node.set_editor_property('texture',texture(files[k],k));node.set_editor_property('sampler_type',{'diff':u.MaterialSamplerType.SAMPLERTYPE_COLOR,'arm':u.MaterialSamplerType.SAMPLERTYPE_MASKS,'normal_gl':u.MaterialSamplerType.SAMPLERTYPE_NORMAL}[k]);
  if k=='diff':assert E.connect_material_property(node,'RGB',u.MaterialProperty.MP_BASE_COLOR)
  elif k=='normal_gl':assert E.connect_material_property(node,'RGB',u.MaterialProperty.MP_NORMAL)
  else:
   assert E.connect_material_property(node,'R',u.MaterialProperty.MP_AMBIENT_OCCLUSION)
   assert E.connect_material_property(node,'G',u.MaterialProperty.MP_ROUGHNESS)
   assert E.connect_material_property(node,'B',u.MaterialProperty.MP_METALLIC)
 E.recompile_material(mat);assert u.EditorAssetLibrary.save_loaded_asset(mat,False),name;materials[key]=mat;return mat
for name,item in manifest.items():
 assert name.startswith('SM_PH_'),name
 opts=u.FbxImportUI()
 for k,v in dict(import_mesh=True,import_as_skeletal=False,import_materials=False,import_textures=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items():opts.set_editor_property(k,v)
 data=opts.static_mesh_import_data
 for k,v in dict(combine_meshes=True,vertex_color_import_option=u.VertexColorImportOption.REPLACE,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,auto_generate_collision=False,generate_lightmap_u_vs=False).items():data.set_editor_property(k,v)
 mesh=task(base/(name+'.fbx'),meshpath,name,opts);assert isinstance(mesh,u.StaticMesh),name
 assert len(mesh.static_materials)==len(item['materials']),(name,len(mesh.static_materials),len(item['materials']))
 for i,files in enumerate(item['materials']):mesh.set_material(i,material(files))
 b=mesh.get_bounding_box();expected=item['bounds_m']; actual=[(b.min.x,b.min.y,b.min.z),(b.max.x,b.max.y,b.max.z)];u.log('KZ_PH_IMPORT_OK '+name+' bounds cm '+str(actual)+' expected source metres '+str(expected))
 # Extents sorted so axis convention swaps still get logged; reject factor-100 size mistakes.
 ext=sorted([actual[1][k]-actual[0][k] for k in range(3)]); theoretical=sorted([(expected[1][k]-expected[0][k])*100 for k in range(3)])
 assert all(abs(a-e)<max(0.75,e*.02) for a,e in zip(ext,theoretical)),(name,ext,theoretical)
 # X/Z must retain the origin, strike direction and handle axis; Y reflection is UE handedness.
 if name.startswith(('SM_PH_Pick','SM_PH_Spade','SM_PH_CrossPein','SM_PH_WoodHammer')):
  for k in (0,2):
   for i in (0,1):assert abs(actual[i][k]-expected[i][k]*100)<max(.8,abs(expected[i][k]*100)*.02),(name,k,actual,expected)
 assert u.EditorAssetLibrary.save_loaded_asset(mesh,False),name
u.log('KZ_PH_IMPORT_COMPLETE '+str(len(manifest)))