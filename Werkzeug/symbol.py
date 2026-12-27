# Programmsymbol: goldene Niete vor rostrotem Grund -> Build/Windows/Application.ico
import bpy,struct,os,math
from mathutils import Vector
bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene
bpy.ops.import_scene.fbx(filepath='D:/BuildTheEiffel/Modelle/fbx/SM_I1.fbx'); n=[o for o in sc.objects if o.type=='MESH'][0]; n.rotation_euler=(.5,.42,0)
def mat(o,c,m=0,r=.35):
    k=bpy.data.materials.new('m'); k.use_nodes=True; b=next(x for x in k.node_tree.nodes if x.type=='BSDF_PRINCIPLED'); b.inputs['Base Color'].default_value=(*c,1); b.inputs['Metallic'].default_value=m; b.inputs['Roughness'].default_value=r; o.data.materials.clear(); o.data.materials.append(k)
mat(n,(1,.62,.14),.3,.35); bpy.ops.mesh.primitive_cube_add(size=1.5,location=(0,1.1,.1)); g=bpy.context.object; g.scale=(1,.25,1); b=g.modifiers.new('b','BEVEL'); b.width=.22; b.segments=6; mat(g,(.48,.085,.03),0,.6)
for p,e in(((-2,-3,3),300),((3,-2,1),90)):
    l=bpy.data.lights.new('l','AREA'); l.energy=e; l.size=2; o=bpy.data.objects.new('l',l); sc.collection.objects.link(o); o.location=p; o.rotation_euler=(-Vector(p)).to_track_quat('-Z','Y').to_euler()
w=bpy.data.worlds.new('w'); sc.world=w; w.color=(.5,.45,.4); c=bpy.data.cameras.new('c'); c.type='ORTHO'; c.ortho_scale=1.62; k=bpy.data.objects.new('c',c); sc.collection.objects.link(k); k.location=(0,-6,.1); k.rotation_euler=(math.pi/2,0,0); sc.camera=k
sc.render.film_transparent=True; sc.view_settings.view_transform='Standard'
for e in('BLENDER_EEVEE','BLENDER_EEVEE_NEXT'):
    try: sc.render.engine=e; break
    except TypeError: pass
D=[]
for s in(16,32,48,64,128,256):
    sc.render.resolution_x=sc.render.resolution_y=s; f=f'D:/BuildTheEiffel/Modelle/symbol_{s}.png'; sc.render.filepath=f; bpy.ops.render.render(write_still=True); D.append((s,open(f,'rb').read()))
o=6+16*len(D); h=struct.pack('<HHH',0,1,len(D)); r=b''
for s,d in D: h+=struct.pack('<BBBBHHII',s%256,s%256,0,0,1,32,len(d),o+len(r)); r+=d
open('D:/BuildTheEiffel/Build/Windows/Application.ico','wb').write(h+r); print('SYMBOL ok')
