# Import only the three mechanical loops and six original start/stop effects.
import unreal as u
from pathlib import Path
names=('schleife_kran','schleife_aufzug','schleife_fracht','kran_an','kran_aus','aufzug_an','aufzug_aus','fracht_an','fracht_aus')
a=u.AssetToolsHelpers.get_asset_tools()
for name in names:
    task=u.AssetImportTask()
    opts=dict(filename='D:/BuildTheEiffel/Modelle/ton/'+name+'.wav',destination_path='/Game/KZ/Ton',destination_name=name,automated=True,replace_existing=True,save=True)
    for key,value in opts.items(): task.set_editor_property(key,value)
    a.import_asset_tasks([task]); assert task.imported_object_paths, name
    w=u.load_asset('/Game/KZ/Ton/'+name); assert w and isinstance(w,u.SoundWave), name
    # The existing runtime loop loader sets bLooping for the three loops.
    assert u.EditorAssetLibrary.save_loaded_asset(w,False), name
    u.log('KZ_MECHANIK_IMPORT_OK '+name)
u.log('KZ_MECHANIK_IMPORT_COMPLETE')
