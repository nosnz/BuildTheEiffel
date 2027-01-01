"""Import only new original cargo/impact SoundWaves, never replace unrelated assets."""
import unreal as u
names=tuple(f"{stem}{i}" for stem in ("auto_aus_erz","auto_aus_kohle","auto_stoss") for i in range(3))
a=u.AssetToolsHelpers.get_asset_tools()
for name in names:
    task=u.AssetImportTask()
    for key,value in dict(filename='D:/BuildTheEiffel/Modelle/ton/'+name+'.wav',destination_path='/Game/KZ/Ton',destination_name=name,automated=True,replace_existing=True,save=True).items():
        task.set_editor_property(key,value)
    a.import_asset_tasks([task])
    assert task.imported_object_paths,name
    w=u.load_asset('/Game/KZ/Ton/'+name)
    assert w and isinstance(w,u.SoundWave),name
    assert u.EditorAssetLibrary.save_loaded_asset(w,False),name
    u.log('KZ_AUTO_TON_IMPORT_OK '+name)
u.log('KZ_AUTO_TON_IMPORT_COMPLETE')
