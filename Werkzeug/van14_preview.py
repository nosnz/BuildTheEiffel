import bpy,math
from mathutils import Vector
bpy.ops.wm.read_factory_settings(use_empty=True)
ROOT='D:/BuildTheEiffel/';S=bpy.context.scene
def make(n,p=(0,0,0),yaw=0):
    before=set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=ROOT+'Modelle/fbx/SM_V14_'+n+'.fbx')
    for o in set(bpy.data.objects)-before:
        o.location=Vector(p);o.rotation_euler.z=math.radians(yaw)
def van(opening=False,turn=0):
    make('VEnte')
    for sx in (-1,1):
        for x,y in ((1.24,.86),(-1.22,.80)):
            make('VRad',(x,sx*y,.29),(180 if sx<0 else 0)+(turn if x>0 else 0))
        for n in ('VTuerB','VTuerR'):
            make(n+('L' if sx>0 else ''),(-1.885,sx*.70,0),-sx*96 if opening else 0)
        for n in ('VFrontB','VFrontR'):
            make(n+('L' if sx<0 else ''),(.70,sx*.654,0),-sx*60 if opening else 0)
def clean():
    for o in list(bpy.data.objects):
        if o.type=='MESH':bpy.data.objects.remove(o,do_unlink=True)
S.render.engine='BLENDER_WORKBENCH';S.display.shading.light='STUDIO';S.display.shading.color_type='VERTEX';S.display.shading.show_cavity=True;S.display.shading.cavity_type='BOTH';S.world=bpy.data.worlds.new('World');S.world.color=(.15,.15,.15);S.display.shading.background_type='WORLD';S.render.resolution_x=1000;S.render.resolution_y=650;S.render.resolution_percentage=100
cam=bpy.data.objects.new('cam',bpy.data.cameras.new('cam'));S.collection.objects.link(cam);S.camera=cam;cam.data.type='ORTHO';cam.data.ortho_scale=5.0
for name,op,turn,loc in [('front_closed',False,34,(4,-6,3)),('rear_closed',False,-34,(-5,-5,2.7)),('front_open',True,-34,(3,-6,3)),('rear_open',True,34,(-5,5,3))]:
    clean();van(op,turn);cam.location=loc;cam.rotation_euler=(Vector((0,0,.8))-cam.location).to_track_quat('-Z','Y').to_euler();S.render.filepath=ROOT+'Saved/LumenQA/Van14_'+name+'.png';bpy.ops.render.render(write_still=True)