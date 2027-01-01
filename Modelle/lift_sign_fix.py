# Export only the corrected lift-ground-sign mesh, never other lift components.
from pathlib import Path
source=Path('D:/BuildTheEiffel/Modelle/lift.py').read_text(encoding='utf-8-sig')
end="fertig('SM_G_LiftFuss',m)"
exec(source[:source.index(end)+len(end)])
o=next(o for o in L if o.name=='SM_G_LiftFuss')
bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
bpy.ops.export_scene.fbx(filepath='D:/BuildTheEiffel/Modelle/fbx/SM_G_LiftFuss.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',colors_type='SRGB',bake_anim=False)
print('KZ_LIFT_SIGN_EXPORT_OK',len(o.data.vertices),len(o.data.polygons),flush=True)