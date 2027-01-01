# Scoped offline import of Unity Labs CC0 real flame, plus both revised oven meshes.
# Run only AFTER the game closes and ofen_fire_export.py succeeds in Blender.
import unreal as u
from pathlib import Path
root=Path('D:/BuildTheEiffel'); dest='/Game/KZ/VFX'
A=u.AssetToolsHelpers.get_asset_tools(); E=u.MaterialEditingLibrary; P=u.MaterialProperty
source=root/'Modelle/VFX/T_OfenFlamme.png'
assert source.is_file(),source

def task(**values):
    t=u.AssetImportTask()
    for k,v in values.items(): t.set_editor_property(k,v)
    A.import_asset_tasks([t])
    assert t.imported_object_paths, values
    return t

task(filename=str(source),destination_path=dest,destination_name='T_OfenFlamme',automated=True,replace_existing=True,save=False)
tex=u.load_asset(dest+'/T_OfenFlamme'); assert isinstance(tex,u.Texture2D)
assert (tex.blueprint_get_size_x(),tex.blueprint_get_size_y())==(2048,1024)
tex.set_editor_property('srgb',True)
tex.set_editor_property('mip_gen_settings',u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
tex.set_editor_property('address_x',u.TextureAddress.TA_CLAMP)
tex.set_editor_property('address_y',u.TextureAddress.TA_CLAMP)
assert u.EditorAssetLibrary.save_loaded_asset(tex,False)
name='M_OfenFlamme'
m=u.load_asset(dest+'/'+name) if u.EditorAssetLibrary.does_asset_exist(dest+'/'+name) else A.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
assert isinstance(m,u.Material)
E.delete_all_material_expressions(m)
m.set_editor_property('blend_mode',u.BlendMode.BLEND_ADDITIVE)
m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property('two_sided',True)
def exp(cls,**properties):
    e=E.create_material_expression(m,cls)
    for k,v in properties.items(): e.set_editor_property(k,v)
    return e
uv=exp(u.MaterialExpressionTextureCoordinate)
t=exp(u.MaterialExpressionTextureObject,texture=tex)
frame=exp(u.MaterialExpressionScalarParameter,parameter_name='Frame',default_value=0.0)
heat=exp(u.MaterialExpressionScalarParameter,parameter_name='Heat',default_value=1.0)
inputs=[]
for n in ('U','Atlas','Frame','Heat'):
    i=u.CustomInput();i.set_editor_property('input_name',n);inputs.append(i)
# 64 original 128x256 cells in 16 columns by 4 rows, half-texel inset.
# Interpolate adjacent frames; transparent edges and black fire background emit nothing.
code="""
float f=fmod(max(Frame,0.0),64.0); float a=floor(f), b=fmod(a+1.0,64.0);
float2 cell=(saturate(U)*float2(127,255)+0.5)/float2(2048,1024);
float2 qa=float2(fmod(a,16),floor(a/16))/float2(16,4)+cell;
float2 qb=float2(fmod(b,16),floor(b/16))/float2(16,4)+cell;
float4 x=Atlas.Sample(AtlasSampler,qa), y=Atlas.Sample(AtlasSampler,qb);
float3 rgb=lerp(x.rgb*x.a,y.rgb*y.a,frac(f));
return rgb*Heat*2.2;
"""
h=exp(u.MaterialExpressionCustom,code=code,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,inputs=inputs)
for n,e in [('U',uv),('Atlas',t),('Frame',frame),('Heat',heat)]:
    assert E.connect_material_expressions(e,'',h,n),n
assert E.connect_material_property(h,'',P.MP_EMISSIVE_COLOR)
# Cooker compiles shader and /Game/KZ is explicitly AlwaysCook.
assert u.EditorAssetLibrary.save_loaded_asset(m,False)
for n in ('SM_WF0','SM_G_Esse'):
    path='/Game/KZ/Modelle/'+n; orig=u.load_asset(path)
    assert isinstance(orig,u.StaticMesh),n
    mats=[(str(x.material_slot_name),x.material_interface) for x in orig.static_materials]
    opts=u.FbxImportUI()
    for k,v in dict(import_mesh=True,import_as_skeletal=False,import_materials=False,import_textures=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items():opts.set_editor_property(k,v)
    data=opts.static_mesh_import_data
    for k,v in dict(combine_meshes=True,vertex_color_import_option=u.VertexColorImportOption.REPLACE,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,auto_generate_collision=False,generate_lightmap_u_vs=False).items(): data.set_editor_property(k,v)
    f=root/'Modelle/fbx'/(n+'.fbx'); assert f.is_file() and f.stat().st_mtime>(root/'Modelle/fein.py').stat().st_mtime, 'export revised model first: '+n
    task(filename=str(f),destination_path='/Game/KZ/Modelle',destination_name=n,automated=True,replace_existing=True,save=False,options=opts)
    mesh=u.load_asset(path);assert isinstance(mesh,u.StaticMesh)
    for i,slot in enumerate(mesh.static_materials):
        material=next((mat for old,mat in mats if old==str(slot.material_slot_name)),mats[min(i,len(mats)-1)][1])
        mesh.set_material(i,material)
    assert u.EditorAssetLibrary.save_loaded_asset(mesh,False)
u.log_warning('KZ_OFEN_FIRE_IMPORT_OK UnityLabs Flame02 CC0 16x4 RGBA, SM_WF0/SM_G_Esse')