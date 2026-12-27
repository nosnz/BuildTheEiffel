# CC0-Material von Poly Haven und ambientCG laden (nur freie Lizenz CC0)
import json,urllib.request,os,sys,concurrent.futures as cf
H={'User-Agent':'asset-fetch/1.0'}
def hol(u,z):
    if os.path.exists(z) and os.path.getsize(z)>1000: return
    os.makedirs(os.path.dirname(z),exist_ok=True); b=urllib.request.urlopen(urllib.request.Request(u,headers=H),timeout=90).read(); open(z,'wb').write(b)
def j(u): return json.load(urllib.request.urlopen(urllib.request.Request(u,headers=H),timeout=60))
TEX={'Gras':('leafy_grass','2k'),'Wiese':('sparse_grass','2k'),'Kies':('sandy_gravel_02','2k'),'Erde':('brown_mud_02','2k'),'Asphalt':('asphalt_02','2k'),'Pflaster':('cobblestone_floor_08','2k'),'Platten':('large_sandstone_blocks_01','2k'),'Putz':('painted_plaster_wall','1k'),'Ziegel':('red_brick_03','1k'),'Holz':('brown_planks_03','1k'),'Rinde':('bark_brown_02','1k'),'Metall':('green_metal_rust','1k'),'Rost':('rusty_metal_02','1k'),'Blech':('metal_plate','1k'),'Dach':('grey_roof_01','1k'),'Fels':('rock_boulder_dry','1k'),'Beton':('concrete_floor_worn_001','1k')}
def tex(k):
    n,r=TEX[k]; f=j('https://api.polyhaven.com/files/'+n); o=[]
    for a,b in(('Diffuse','c'),('nor_dx','n'),('Rough','r'),('AO','o'),('Displacement','h')):
        if a in f and r in f[a]: hol(f[a][r]['jpg']['url'],f'tex/{k}_{b}.jpg'); o.append(b)
    return k,n,''.join(o)
def hdr(n):
    f=j('https://api.polyhaven.com/files/'+n); hol(f['hdri']['4k']['hdr']['url'],f'himmel/{n}.hdr'); return n
def mod(n):
    f=j('https://api.polyhaven.com/files/'+n)['gltf']['1k']['gltf']; hol(f['url'],f'mod/{n}/{n}.gltf'); [hol(v['url'],f'mod/{n}/{p}') for p,v in f['include'].items()]; return n
def bild(a): 
    p=a['previewImage'].get('512-PNG') or list(a['previewImage'].values())[-1]; hol(p,f'vorschau/{a["assetId"]}.png'); return a['assetId']
if __name__=='__main__':
    with cf.ThreadPoolExecutor(6) as p:
        A=[p.submit(tex,k) for k in TEX]+[p.submit(hdr,n) for n in('kloofendal_48d_partly_cloudy_puresky','kloofendal_43d_clear_puresky')]
        L=[a for a in json.load(open('acg_leaf.json',encoding='utf8'))['foundAssets'] if a['assetId'].startswith('LeafSet')]; A+=[p.submit(bild,a) for a in L]
        for a in A:
            try: print(a.result())
            except Exception as e: print('FEHLER',repr(e)[:200])
