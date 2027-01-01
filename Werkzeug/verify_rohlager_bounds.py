import bpy
from mathutils import Vector
bpy.ops.wm.read_factory_settings(use_empty=True)
for n in ('SM_Art_RohErz','SM_Art_RohKohle'):
    prior=set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath='D:/BuildTheEiffel/Modelle/fbx/'+n+'.fbx')
    for o in set(bpy.data.objects)-prior:
        if o.type=='MESH':
            v=[o.matrix_world@Vector(p) for p in o.bound_box]
            lo=[min(p[i] for p in v) for i in range(3)];hi=[max(p[i] for p in v) for i in range(3)]
            print(n,lo,hi)