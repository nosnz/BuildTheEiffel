# Import approved CC BY 4.0 FSC Zuk derivative; run once before integrated build.
import unreal as u
from pathlib import Path
A=u.AssetToolsHelpers.get_asset_tools(); E=u.MaterialEditingLibrary; P=u.MaterialProperty
root=Path('D:/BuildTheEiffel/Modelle/vendor_zuk'); Z='/Game/KZ/Zuk'; M='/Game/KZ/Modelle'
def prop(o,**kw):
 for k,v in kw.items(): o.set_editor_property(k,v)
def import_file(file,folder,name,opts=None):
 t=u.AssetImportTask(); prop(t,filename=str(file),destination_path=folder,destination_name=name,automated=True,replace_existing=True,save=False)
 if opts: prop(t,options=opts)
 A.import_asset_tasks([t]); assert t.imported_object_paths,name
 x=u.load_asset(folder+'/'+name); assert x,name;return x
tex={}
for name,file,norm,srgb in [('Diffuse','diffuse.jpg',False,True),('Normal','normal.jpg',True,False),('Spec','specular.jpg',False,False)]:
 x=import_file(root/'textures_verbatim'/file,Z,'T_Zuk_'+name);prop(x,srgb=srgb)
 if norm:prop(x,compression_settings=u.TextureCompressionSettings.TC_NORMALMAP,flip_green_channel=True)
 assert u.EditorAssetLibrary.save_loaded_asset(x,False),name;tex[name]=x

def new(name):
 m=u.load_asset(Z+'/M_'+name)
 if not m:m=A.create_asset('M_'+name,Z,u.Material,u.MaterialFactoryNew())
 else:E.delete_all_material_expressions(m)
 prop(m,used_with_instanced_static_meshes=True);return m
def ex(m,c,**kwargs):
 x=E.create_material_expression(m,c);prop(x,**kwargs);return x
def con(x,y,p):E.connect_material_expressions(x,'',y,p)
def attach(x,p,out=''):E.connect_material_property(x,out,p)
def constant(m,v):return ex(m,u.MaterialExpressionConstant,r=v)
def rgb(m,v):return ex(m,u.MaterialExpressionConstant3Vector,constant=u.LinearColor(*v,1))
def hlsl(m,code,typ,inputs):
 ins=[]
 for name,x in inputs:
  a=u.CustomInput();prop(a,input_name=name);ins.append(a)
 h=ex(m,u.MaterialExpressionCustom,code=code,output_type=typ,inputs=ins)
 for name,x in inputs:con(x,h,name)
 return h
def sample(m,key,uv):
 typ=u.MaterialSamplerType.SAMPLERTYPE_NORMAL if key=='Normal' else u.MaterialSamplerType.SAMPLERTYPE_COLOR if key=='Diffuse' else u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
 x=ex(m,u.MaterialExpressionTextureSample,texture=tex[key],sampler_type=typ);con(uv,x,'UVs');return x
# Logos are nonessential to the asset. Remap tiny UV patches across all three maps, preserving wear outside them.
# Coordinates are original 2048-pixel top-origin atlas regions. Visual confirmation required in cooked render.
uvcode="""float2 p=UV*2048;
if(p.x>=245&&p.x<=438&&p.y>=772&&p.y<=819) p=float2(454+(p.x-245)*.17,838+(p.y-772)*.25);
if(p.x>=1180&&p.x<=1310&&p.y>=798&&p.y<=825) p=float2(1340+(p.x-1180)*.20,844+(p.y-798)*.22);
if(p.x>=700&&p.x<=745&&p.y>=850&&p.y<=921) p=float2(750+(p.x-700)*.22,925+(p.y-850)*.12);
if(p.x>=76&&p.x<=113&&p.y>=1857&&p.y<=1902) p.y-=63;
if(p.x>=58&&p.x<=327&&p.y>=1026&&p.y<=1080) p=float2(330+(p.x-58)*.07,1090+(p.y-1026)*.15);
return p/2048;"""
mat={}
for name in ['Zuk_Atlas','Zuk_Glass']:
 m=new(name);uv=hlsl(m,uvcode,u.CustomMaterialOutputType.CMOT_FLOAT2,[('UV',ex(m,u.MaterialExpressionTextureCoordinate))]);d=sample(m,'Diffuse',uv);n=sample(m,'Normal',uv);spec=sample(m,'Spec',uv)
 if name=='Zuk_Atlas':
  # The original blue paint remains default; paint upgrade tint only affects blue-green pigment, not rust/rubber.
  pins=[(c,ex(m,u.MaterialExpressionPerInstanceCustomData,data_index=i,const_default_value=1)) for i,c in enumerate(('R','G','B'))]
  shade=hlsl(m,"float3 tint=float3(R,G,B); float mask=smoothstep(.011,.06,C.b-C.r)*smoothstep(.004,.035,C.g-C.r); float3 target=C*lerp(1,2.1*tint,.68); float useTint=saturate(length(tint-1)*3); return lerp(C,target,mask*useTint);",u.CustomMaterialOutputType.CMOT_FLOAT3,[('C',d)]+pins);attach(shade,P.MP_BASE_COLOR);attach(n,P.MP_NORMAL)
  rough=hlsl(m,'return clamp(.91-S.r*.65,.31,.89);',u.CustomMaterialOutputType.CMOT_FLOAT1,[('S',spec)]);attach(rough,P.MP_ROUGHNESS);attach(constant(m,.23),P.MP_METALLIC)
 else:
  prop(m,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,two_sided=True);attach(d,P.MP_BASE_COLOR);attach(constant(m,.48),P.MP_OPACITY);attach(constant(m,.35),P.MP_ROUGHNESS)
 assert u.EditorAssetLibrary.save_loaded_asset(m,False),name;mat[name]=m
for name,(color,rough,metal) in {
 'Zuk_InteriorMetal':((.12,.19,.19),.66,.35),'Zuk_Rubber':((.025,.024,.021),.88,0),'Zuk_Seat':((.13,.09,.058),.85,0),'Zuk_SeatEdge':((.071,.048,.03),.78,0),'Zuk_Wood':((.21,.13,.065),.87,0),'Zuk_WoodDark':((.105,.068,.035),.92,0),'Zuk_Metal':((.19,.19,.17),.54,.76),'Zuk_Dark':((.027,.031,.029),.78,.07),'Zuk_Gauge':((.053,.052,.045),.6,.03)}.items():
 m=new(name);attach(rgb(m,color),P.MP_BASE_COLOR);attach(constant(m,rough),P.MP_ROUGHNESS);attach(constant(m,metal),P.MP_METALLIC);assert u.EditorAssetLibrary.save_loaded_asset(m,False);mat[name]=m
for f in sorted((root/'fbx_v2').glob('*.fbx')):
 n=f.stem;opts=u.FbxImportUI();prop(opts,import_mesh=True,import_as_skeletal=False,import_materials=False,import_textures=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH)
 prop(opts.static_mesh_import_data,combine_meshes=True,vertex_color_import_option=u.VertexColorImportOption.REPLACE,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,auto_generate_collision=False,generate_lightmap_u_vs=False)
 mesh=import_file(f,M,n,opts);assert isinstance(mesh,u.StaticMesh)
 for i,slot in enumerate(mesh.static_materials):
  name=str(slot.material_slot_name); name=next((k for k in mat if name.startswith(k)),name);assert name in mat,(n,name);mesh.set_material(i,mat[name])
 assert u.EditorAssetLibrary.save_loaded_asset(mesh,False),n;u.log('KZ_ZUK_IMPORT_OK '+n)
u.log('KZ_ZUK_IMPORT_COMPLETE')
