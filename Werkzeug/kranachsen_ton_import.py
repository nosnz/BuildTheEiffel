import unreal as u
names=("schleife_kran_katze","schleife_kran_seil","schleife_kran_dreh","kran_katze_an","kran_katze_aus","kran_seil_an","kran_seil_aus","kran_dreh_an","kran_dreh_aus")
a=u.AssetToolsHelpers.get_asset_tools()
for name in names:
    task=u.AssetImportTask()
    for key,value in dict(filename='D:/BuildTheEiffel/Modelle/ton/'+name+'.wav',destination_path='/Game/KZ/Ton',destination_name=name,automated=True,replace_existing=True,save=True).items(): task.set_editor_property(key,value)
    a.import_asset_tasks([task]); assert task.imported_object_paths,name
    w=u.load_asset('/Game/KZ/Ton/'+name); assert w and isinstance(w,u.SoundWave),name
    assert u.EditorAssetLibrary.save_loaded_asset(w,False),name
    u.log('KZ_KRANACHSEN_IMPORT_OK '+name)
u.log('KZ_KRANACHSEN_IMPORT_COMPLETE')
