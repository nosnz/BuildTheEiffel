import json,collections,math
H=json.load(open('haeuser.json',encoding='utf8'))['elements'];R=json.load(open('rest.json',encoding='utf8'))['elements'];B=json.load(open('baeume.json',encoding='utf8'))['elements']
C=collections.Counter
print(len(H),C(e['type'] for e in H),sum(len(e.get('geometry',[])) for e in H)); print('levels',sum('building:levels' in e['tags'] for e in H),'height',sum('height' in e['tags'] for e in H),C(e['tags'].get('building:levels') for e in H).most_common(14)); print(C(e['tags']['building'] for e in H).most_common(12))
print(len(R),C(next((k+'='+e['tags'][k] for k in('highway','leisure','landuse','natural','amenity') if k in e['tags']),'?') for e in R).most_common(40)); print('baeume',len(B)); print('width',sum('width' in e['tags'] for e in R),'lanes',sum('lanes' in e['tags'] for e in R))
la0,lo0=48.85837,2.294481; r=math.radians(45)
def xy(la,lo): e=(lo-lo0)*111320*math.cos(math.radians(la0)); n=(la-la0)*111132; return (e-n)*.70710678,(-e-n)*.70710678
for e in H+R:
    n=e['tags'].get('name','')
    g=e.get('geometry') or [p for m in e.get('members',[]) for p in (m.get('geometry') or [])]
    if any(k in n for k in('Tour Eiffel','Chaillot','cole Militaire','cole militaire','Dôme','Triomphe','Pilier','Hôtel des Inv','Champ de Mars','Iéna','La Seine','Invalides')) and g:
        q=[xy(p['lat'],p['lon']) for p in g if p]; print(e['type'],n,{k:v for k,v in e['tags'].items() if k in('building','highway','height','building:levels','natural','leisure')},[round(f(p[i] for p in q)) for i in(0,1) for f in(min,max)])
