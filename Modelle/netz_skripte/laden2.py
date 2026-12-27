import json,laden as l,concurrent.futures as cf,zipfile,io,os
l.TEX.update({'Kies':('gravel_ground_01','2k'),'Stahl':('rust_coarse_01','1k'),'Holz':('rough_wood','1k'),'Erde':('dirt_floor','2k'),'Stoff':('rough_linen','1k'),'Leder':('brown_leather','1k'),'Beton':('concrete_wall_003','1k')})
for k in('Kies','Holz','Erde','Beton'):
    for b in 'cnroh':
        if os.path.exists(f'tex/{k}_{b}.jpg'): os.remove(f'tex/{k}_{b}.jpg')
def blatt(i):
    a=[x for x in json.load(open('acg_leaf.json',encoding='utf8'))['foundAssets'] if x['assetId']==i][0]; d=a['downloadFolders']['default']['downloadFiletypeCategories']['zip']['downloads']; u=[x for x in d if x['attribute']=='2K-JPG'][0]['downloadLink']; l.hol(u,f'blatt/{i}.zip'); z=zipfile.ZipFile(f'blatt/{i}.zip')
    for n in z.namelist():
        if n.endswith('.jpg') and any(q in n for q in('Color','Opacity')): open(f'blatt/{i}_{"c" if "Color" in n else "a"}.jpg','wb').write(z.read(n))
    return i
with cf.ThreadPoolExecutor(6) as p:
    for a in [p.submit(l.tex,k) for k in('Kies','Stahl','Holz','Erde','Stoff','Leder','Beton')]+[p.submit(blatt,i) for i in('LeafSet024','LeafSet010','LeafSet014')]:
        try: print(a.result())
        except Exception as e: print('FEHLER',repr(e)[:300])
