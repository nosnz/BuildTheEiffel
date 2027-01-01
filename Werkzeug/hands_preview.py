import bpy
from mathutils import Vector
ROOT='D:/BuildTheEiffel/'
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
# Load the exact FBX artefacts that Unreal imports, not a separately-built visual mockup.
for name,y in [('SM_F_SculptHandR',0),('SM_F_SculptHandLIdle',.19)]:
    before=set(bpy.data.objects);bpy.ops.import_scene.fbx(filepath=ROOT+'Modelle/fbx/'+name+'.fbx')
    for o in set(bpy.data.objects)-before:
        if o.type=='MESH':o.location.y+=y;print(name,o.dimensions[:],flush=True)
bpy.ops.mesh.primitive_cylinder_add(vertices=32,radius=.0175,depth=.24,location=(.062,.012,.02));shaft=bpy.context.object
col=shaft.data.color_attributes.new(name='Col',type='BYTE_COLOR',domain='CORNER')
for d in col.data:d.color=(.5,.28,.10,1)
shaft.data.color_attributes.active_color_index=0
sc.world=bpy.data.worlds.new('Studio');sc.world.color=(.12,.12,.12);sc.render.engine='BLENDER_WORKBENCH';sc.display.shading.light='STUDIO';sc.display.shading.studiolight_rotate_z=.45;sc.display.shading.color_type='VERTEX';sc.display.shading.show_cavity=True;sc.display.shading.cavity_type='BOTH';sc.display.shading.curvature_ridge_factor=1.15;sc.display.shading.curvature_valley_factor=.85;sc.display.shading.background_type='WORLD';sc.render.resolution_x=900;sc.render.resolution_y=650;sc.render.resolution_percentage=100
cam=bpy.data.objects.new('cam',bpy.data.cameras.new('cam'));sc.collection.objects.link(cam);sc.camera=cam;cam.data.type='ORTHO';cam.data.ortho_scale=.36;cam.location=(.34,-.24,.23);cam.rotation_euler=(Vector((.025,.095,0))-cam.location).to_track_quat('-Z','Y').to_euler();sc.render.filepath=ROOT+'Saved/LumenQA/SculptHandsPreview.png';bpy.ops.render.render(write_still=True)
