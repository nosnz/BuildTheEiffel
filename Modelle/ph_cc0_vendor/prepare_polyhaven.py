# No rendering: import CC0 glTF, preserve original files, export new FBX and UV-linked material manifest.
import bpy,json,pathlib
from mathutils import Matrix,Vector
ROOT=pathlib.Path(__file__).resolve().parent
OUT=ROOT/'prepared_fbx';OUT.mkdir(exist_ok=True)
manifest={}
def imported(asset):
 bpy.ops.wm.read_factory_settings(use_empty=True)
 p=next((ROOT/asset).glob('*.gltf'));doc=json.loads(p.read_text(encoding='utf-8'));bpy.ops.import_scene.gltf(filepath=str(p));objs=[o for o in bpy.context.scene.objects if o.type=='MESH'];assert objs
 return objs,doc
def texture_manifest(doc,asset):
 def image(ref):return str((ROOT/asset/doc['images'][doc['textures'][ref['index']]['source']]['uri']).resolve())
 return {m['name']:{'diff':image(m['pbrMetallicRoughness']['baseColorTexture']),'arm':image(m['pbrMetallicRoughness']['metallicRoughnessTexture']),'normal_gl':image(m['normalTexture'])} for m in doc['materials']}
def freeze(obj,translate=True):
 M=obj.matrix_world.copy()
 if not translate:M.translation=Vector((0,0,0))
 obj.data=obj.data.copy();obj.data.transform(M);obj.matrix_world=Matrix.Identity(4)
def bounds(o):return [[min(v.co[i] for v in o.data.vertices) for i in range(3)],[max(v.co[i] for v in o.data.vertices) for i in range(3)]]
def export(o,name,asset,doc):
 bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o;original=o.name;o.name=name
 mats=texture_manifest(doc,asset);slots=[s.material.name for s in o.material_slots];assert all(m in mats for m in slots),(name,slots,mats)
 bpy.ops.export_scene.fbx(filepath=str(OUT/(name+'.fbx')),use_selection=True,object_types={'MESH'},apply_unit_scale=True,axis_forward='X',axis_up='Z',add_leaf_bones=False,mesh_smooth_type='FACE',path_mode='STRIP')
 manifest[name]={'source':asset,'materials':[mats[m] for m in slots],'bounds_m':bounds(o),'triangles':sum(len(p.vertices)-2 for p in o.data.polygons)};print('PH_PREPARED',name,manifest[name]['bounds_m'],manifest[name]['triangles'],flush=True);o.name=original
def tool(asset,name,transform,variants=()):
 objs,doc=imported(asset);assert len(objs)==1;ob=objs[0];freeze(ob)
 for v in ob.data.vertices:v.co=transform(v.co.copy())
 ob.data.update();export(ob,name,asset,doc)
 for vn,fn in variants:
  c=ob.copy();c.data=ob.data.copy();bpy.context.collection.objects.link(c)
  for v in c.data.vertices:v.co=fn(v.co.copy())
  c.data.update();export(c,vn,asset,doc);bpy.data.objects.remove(c,do_unlink=True)
def wider(co,f,lo,hi,axis):
 u=min(1.,max(0.,(co.z-lo)/(hi-lo)));u=u*u*(3-2*u);co[axis]*=1+(f-1)*u;return co
# Blender glTF uses Z=source Y, Y=-source Z. Origin matches old grip, +X is strike face.
tool('picke_dirty_01','SM_PH_Pick0',lambda v:Vector(((v.x+.001)*.78,(v.y-.006)*.78,(v.z+.187)*.78)),[('SM_PH_Pick1',lambda v:wider(v,1.22,.55,.69,0))])
# Correct scoop direction and broad side, preserve handle radius and 0.148 m from butt.
tool('rusted_spade_01','SM_PH_Spade0',lambda v:Vector((v.y-.007,v.x,.45-v.z)),[('SM_PH_Spade1',lambda v:wider(v,1.25,.56,.73,1)),('SM_PH_Spade2',lambda v:wider(v,1.45,.56,.73,1))])
# source broad striking faces at -X, rotate to +X; original grip/socket range.
tool('cross_pein_hammer','SM_PH_CrossPein',lambda v:Vector((-v.x*1.55,-v.y*1.55,v.z*1.55+.056)))
tool('wooden_hammer_01','SM_PH_WoodHammer',lambda v:Vector((-v.x*1.65,-v.y*1.65,v.z*1.65+.075)))
# closed chest at ground-plane pivot, all original lid/latch/body geometry.
objs,doc=imported('wooden_crate_01')
for ob in objs:freeze(ob)
bpy.ops.object.select_all(action='DESELECT')
for ob in objs:ob.select_set(True)
bpy.context.view_layer.objects.active=objs[0];bpy.ops.object.join();ob=bpy.context.object
lo,hi=bounds(ob);ob.data.transform(Matrix.Translation(-Vector(((lo[0]+hi[0])/2,(lo[1]+hi[1])/2,lo[2]))));export(ob,'SM_PH_Crate','wooden_crate_01',doc)
# separate pipe modules, remove gallery arrangement while preserving maker-local pivots.
objs,doc=imported('modular_industrial_pipes_01')
for ob in objs:
 suffix=ob.name.rsplit('pipe',1)[-1];assert suffix.isdigit(),ob.name;freeze(ob,False);export(ob,'SM_PH_Pipe'+suffix,'modular_industrial_pipes_01',doc)
(OUT/'prepared_manifest.json').write_text(json.dumps(manifest,indent=2),encoding='utf-8');print('PH_PREPARE_COMPLETE',len(manifest),flush=True)