# Echtes Paris aus OpenStreetMap-Daten (ODbL, (c) OpenStreetMap-Mitwirkende). Blender-Meter: +X Suedost, +Y Nordost; Unreal spiegelt Y
import bpy,json,math,random,struct,os,sys,numpy as np
from collections import defaultdict
from mathutils import Vector
from mathutils.geometry import tessellate_polygon
D='D:/BuildTheEiffel/Modelle/'; OUT=D+'fbx/'; R=random.Random(1889)
bpy.ops.wm.read_factory_settings(use_empty=True); MA={n:bpy.data.materials.new(n) for n in('Matt','Haus','Grund')}
hx=lambda h:tuple(int(h[i:i+2],16)/255 for i in(0,2,4))
la0,lo0=48.85837,2.294481; ce=math.cos(math.radians(la0))*111320
def xy(p): e=(p['lon']-lo0)*ce; n=(p['lat']-la0)*111132; return ((e-n)*.70710678-9.5,(e+n)*.70710678+7.5)
lade=lambda n:json.load(open(D+'osm/'+n+'.json',encoding='utf8'))['elements']
fl=lambda r:sum(r[i-1][0]*r[i][1]-r[i][0]*r[i-1][1] for i in range(len(r)))/2
def ringe(teile): # Wegstuecke zu Ringen verbinden
    teile=[t for t in teile if len(t)>1]; r=[]
    while teile:
        c=teile.pop()
        while c[0]!=c[-1]:
            for i,t in enumerate(teile):
                if t[0]==c[-1]: c=c+t[1:]; teile.pop(i); break
                if t[-1]==c[-1]: c=c+t[::-1][1:]; teile.pop(i); break
            else: break
        if len(c)>3: r.append(c[:-1] if c[0]==c[-1] else c)
    return r
def poly(e):
    if e['type']=='way': g=[xy(p) for p in e.get('geometry',[]) if p]; return ([g[:-1]],[]) if len(g)>3 and g[0]==g[-1] else ([],[])
    g=lambda rolle:ringe([[xy(p) for p in m['geometry'] if p] for m in e['members'] if m.get('geometry') and m.get('role','outer') in rolle]); return g(('outer','outline','')),g(('inner',))
def sauber(r):
    q=[]
    for p in r:
        if not q or math.dist(p,q[-1])>.35: q.append(p)
    while len(q)>3 and math.dist(q[0],q[-1])<=.35: q.pop()
    return q
def richt(r,ccw): return r if (fl(r)>0)==ccw else r[::-1]
def drin(p,r):
    x,y=p; b=False
    for i in range(len(r)):
        (a,c),(d,f)=r[i-1],r[i]
        if (c>y)!=(f>y) and x<(d-a)*(y-c)/(f-c)+a: b=not b
    return b
class N: # Netz aus Vierecken und Dreiecken mit Farbe und zwei UV-Saetzen
    def __init__(s): s.v=[]; s.f=[]; s.c=[]; s.u=[]; s.h=[]
    def add(s,ps,c,uv=None,h=0): i=len(s.v); s.v+=ps; s.f.append(tuple(range(i,i+len(ps)))); s.c+=[c]*len(ps); s.u+=uv or [(0,-5)]*len(ps); s.h+=[h]*len(ps)
    def flaeche(s,ring,loch,z,c,uv=(0,-5)):
        rs=[[Vector((x,y,0)) for x,y in r] for r in [ring]+loch]; pk=[p for r in rs for p in r]
        for t in tessellate_polygon(rs):
            a,b,d=(pk[k] for k in t); n=(b-a).cross(d-a).z
            if abs(n)<1e-4: continue
            s.add([(p.x,p.y,z) for p in ((a,b,d) if n>0 else (a,d,b))],c,[uv]*3)
    def anlegen(s):
        v,f,c,u,h=s.v,s.f,s.c,s.u,s.h; s.v,s.f,s.c,s.u,s.h=[],[],[],[],[]
        for q in f:
            P=[v[i] for i in q]; k=c[q[0]]; xs=[p[0] for p in P]; ys=[p[1] for p in P]; e=eben(min(xs),max(xs),min(ys),max(ys)); steil=max(p[2] for p in P)-min(p[2] for p in P)>.01
            if e is not None or steil: e=e or 0; s.add([(p[0],p[1],p[2]+e) for p in P],k); continue
            z=P[0][2]; I=range(int((min(xs)-G0)//GS),int((max(xs)-G0)//GS)+1); J=range(int((min(ys)-G0)//GS),int((max(ys)-G0)//GS)+1); P=[p[:2] for p in P]
            for i in I:
                sp=schnitt(schnitt(P,1,0,G0+i*GS),-1,0,-(G0+(i+1)*GS))
                if len(sp)<3: continue
                for j in J:
                    ze=schnitt(schnitt(sp,0,1,G0+j*GS),0,-1,-(G0+(j+1)*GS))
                    if len(ze)<3: continue
                    cc=(i-j)*GS
                    for t in(schnitt(ze,1,-1,cc),schnitt(ze,-1,1,-cc)):
                        if len(t)>2 and abs(fl(t))>1e-3: s.add([(x,y,z+hoch(x,y)) for x,y in t],k)
    def raus(s,n,ma):
        if not s.f: return 0
        me=bpy.data.meshes.new(n); me.from_pydata(s.v,[],s.f); me.materials.append(MA[ma]); c=me.color_attributes.new('Col','BYTE_COLOR','CORNER'); c.data.foreach_set('color_srgb',np.array([(*x,1) for x in s.c],np.float32).ravel()); me.color_attributes.active_color_index=0; me.color_attributes.render_color_index=0
        me.uv_layers.new(name='UV').data.foreach_set('uv',np.array(s.u,np.float32).ravel()); me.uv_layers.new(name='UV2').data.foreach_set('uv',np.array([(x,0) for x in s.h],np.float32).ravel())
        o=bpy.data.objects.new(n,me); bpy.context.scene.collection.objects.link(o); bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
        bpy.ops.export_scene.fbx(filepath=OUT+n+'.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',bake_anim=False,colors_type='SRGB'); return sum(len(f)-2 for f in s.f)
rest=lade('rest')
seine=[e for e in rest if e['tags'].get('name')=='La Seine' and e['type']=='relation'][0]; SA,SI=poly(seine); SA.sort(key=lambda r:-abs(fl(r))); fluss=sauber(SA[0]); inseln=[sauber(i) for i in SI if len(sauber(i))>2 and drin(i[0],SA[0])]
boot=[]; mx=-248
for y in range(-1100,1101,50):
    xs=sorted(a[0]+(y-a[1])*(b[0]-a[0])/(b[1]-a[1]) for a,b in((fluss[i-1],fluss[i]) for i in range(len(fluss))) if (a[1]>y)!=(b[1]>y)); boot.append((xs,y))
def mitten(l):
    r=[]; m=-248
    for xs,y in l:
        iv=[(xs[i],xs[i+1]) for i in range(0,len(xs)-1,2)]; iv=[i for i in iv if i[0]-80<m<i[1]+80]
        if not iv: break
        a,b=min(iv,key=lambda i:abs((i[0]+i[1])/2-m)); m=(a+b)/2; r.append((m,y))
    return r
z=len(boot)//2; boot=mitten(boot[:z+1][::-1])[::-1]+mitten(boot[z:])[1:]
# ================================================================ Gelaende: Huegel von Chaillot jenseits der Seine, sanfte Kuppen in den Parkgaerten. Raster 10 m, je Zelle zwei Dreiecke
from mathutils import noise as NO
G0,GN,GS=-3900,781,10
def ufer(y):
    y=max(-1100,min(1100,y)); i=min(len(boot)-2,max(0,int((y-boot[0][1])/50))); a,b=boot[i],boot[i+1]; return a[0]+(b[0]-a[0])*(y-a[1])/(b[1]-a[1])
sm=lambda t:(lambda t:t*t*(3-2*t))(max(0,min(1,t)))
def roh_h(x,y):
    h=22*sm((ufer(y)-92-x)/205)
    if abs(y)<115:
        k=sm((abs(y)-44)/14)*sm((108-abs(y))/12)*sm((x-148)/18)*sm((800-x)/20)+sm((abs(y)-72)/10)*sm((108-abs(y))/8)*sm((x+128)/15)*sm((40-x)/15)
        if k>0: h+=k*2.3*max(0,NO.noise(Vector((x*.035,y*.035,3)))*1.9+.25)
    return h
GH=[[0.]*GN for _ in range(GN)]
for i in range(GN):
    x=G0+i*GS
    if x>820: continue
    for j in range(GN): GH[i][j]=round(roh_h(x,G0+j*GS),2)
def hoch(x,y):
    u=min(GN-1.001,max(0,(x-G0)/GS)); v=min(GN-1.001,max(0,(y-G0)/GS)); i,j=int(u),int(v); f,g=u-i,v-j; a,b,c,d=GH[i][j],GH[i+1][j],GH[i+1][j+1],GH[i][j+1]
    return a+(b-a)*f+(c-b)*g if f>=g else a+(d-a)*g+(c-d)*f
def eben(x0,x1,y0,y1): # Hoehe, wenn der ganze Bereich flach ist
    i0,i1=[max(0,min(GN-1,int((x-G0)//GS)+k)) for x,k in((x0,0),(x1,1))]; j0,j1=[max(0,min(GN-1,int((y-G0)//GS)+k)) for y,k in((y0,0),(y1,1))]; h=GH[i0][j0]
    for i in range(i0,i1+1):
        z=GH[i][j0:j1+1]
        if min(z)!=h or max(z)!=h: return None
    return h
def schnitt(p,a,b,c): # Vieleck an der Geraden a*x+b*y=c abschneiden, behaelt >=
    q=[]
    for i in range(len(p)):
        u,v=p[i-1],p[i]; du,dv=a*u[0]+b*u[1]-c,a*v[0]+b*v[1]-c
        if (du>=0)!=(dv>=0): t=du/(du-dv); q.append((u[0]+(v[0]-u[0])*t,u[1]+(v[1]-u[1])*t))
        if dv>=0: q.append(v)
    return q
# ================================================================ Gebaeude
WEG=[(-78,80,-80,80),(58,130,-60,60),(-720,-540,-240,232),(884,948,-112,112),(1100,1240,640,790),(-1225,-1150,1205,1275)] # Turm, Baustelle, eigene Wahrzeichen (Y ist hier Nordost)
STEIN=[hx(x) for x in 'EBDDBC E6D2A6 F3E8D0 E0C99A EAD9C0 F0DCC0 E9C9A8 F1D9B0 E4D8CC D9DCD8 EBC3A4 F2E3BE'.split()]; ZIEGEL=[hx(x) for x in 'B4654A C27A56 A85A48 C98F6A'.split()]; MARK=[hx(x) for x in 'C0392B 1F6B4F 2B4C7E D9822B 7A2F45 E0B03A'.split()]; SCHIEFER=[hx(x) for x in '5A6470 636E7A 6C7680 7D8893 555E69'.split()]; ZINK=[hx(x) for x in '9AA5AE 8E9AA5 A5AEB4'.split()]
roh=[]; lev=defaultdict(list)
for e in lade('haeuser'):
    # Modern TDF transmitter/attached annexes overlap the historical NE tower foundation.
    if e.get('id') in (335260394,69034130,69034132,69034172,69034176): continue
    t=e['tags']; A,I=poly(e)
    if t['building'] in('tower','no') or t.get('location')=='underground': continue
    def zahl(k):
        try: return float(t[k].split(';')[0].split(' ')[0].replace(',','.'))
        except Exception: return None
    for a in A:
        a=sauber(a)
        if len(a)<3: continue
        f=abs(fl(a)); m=(sum(p[0] for p in a)/len(a),sum(p[1] for p in a)/len(a))
        if f<9 or any(x0<m[0]<x1 and y0<m[1]<y1 for x0,x1,y0,y1 in WEG): continue
        l=zahl('building:levels'); H=zahl('height')
        if l and l>1: lev[(int(m[0]//120),int(m[1]//120))].append(l)
        roh.append((richt(a,True),[richt(sauber(i),False) for i in I if len(sauber(i))>2 and drin(i[0],a)],f,m,l,H,t))
haus=[]
for a,I,f,m,l,H,t in roh:
    if not l:
        q=[x for i in(-1,0,1) for j in(-1,0,1) for x in lev.get((int(m[0]//120)+i,int(m[1]//120)+j),[])]; l=sorted(q)[len(q)//2] if q else 6; l=max(1,round(l+R.choice((-1,0,0,1))))
        if f<45: l=min(l,2 if f<25 else 4)
        if abs(m[1])<112 and -340<m[0]<860 and f<1200: l=1
    if H: l=max(1,round((H-1)/3.1))
    haus.append((a,I,f,m,int(min(l,60)),t))
key=lambda a,b:tuple(sorted(((round(a[0],1),round(a[1],1)),(round(b[0],1),round(b[1],1)))))
def hoehe(l): return 3.6 if l<=1 else 4.2+3.1*(l-1)
kante=defaultdict(list)
for n,(a,I,f,m,l,t) in enumerate(haus):
    for r in [a]+I:
        for i in range(len(r)): kante[key(r[i-1],r[i])].append(n)
def innen(r,d):
    q=[]; n=len(r)
    for i in range(n):
        a,b,c=Vector(r[i-1]),Vector(r[i]),Vector(r[(i+1)%n]); u=(b-a).normalized(); w=(c-b).normalized(); nu=Vector((-u.y,u.x)); nw=Vector((-w.y,w.x)); s=1+nu.dot(nw)
        if s<.35: return None
        q.append(tuple(b+(nu+nw)*(d/s)))
    for i in range(n):
        if (Vector(q[i])-Vector(q[i-1])).dot(Vector(r[i])-Vector(r[i-1]))<.1: return None
    return q
hebung=[]; kachel=defaultdict(N); GR=380; fest=[]; dreieck=0
for n,(a,I,f,m,l,t) in enumerate(haus):
    dist=math.hypot(*m); K=kachel[(math.floor(m[0]/GR+.5),math.floor(m[1]/GR+.5))]; h=R.random(); st=R.choice(ZIEGEL if R.random()<.09 else STEIN); w=R.uniform(.93,1.04); st=tuple(min(1,x*w) for x in st); mans=5<=l<=8 and t['building']not in('church','retail','roof','cathedral'); eav=hoehe(l-1) if mans else hoehe(l); top=eav+(3.0 if mans else 0); hell=tuple(min(1,x*1.05) for x in st); mod=l>8 or (not mans and l>2 and h<.4)
    anf=len(K.v); hebe=hoch(*m); hebung.append((K,anf,hebe))
    if t['building']=='roof': K.flaeche(a,[],4.2,ZINK[0]); K.flaeche(a[::-1],[],4.1,ZINK[1]); continue
    for r in [a]+I:
        for i in range(len(r)):
            p,q=r[i-1],r[i]; L=math.dist(p,q); mit=[haus[k] for k in kante[key(p,q)] if k!=n]; nb=max([(hoehe(x[4]-1) if 5<=x[4]<=8 else hoehe(x[4])) for x in mit],default=-1)
            if dist<1320: fest.append((p,q)) if not mit else None
            if nb>=eav-.5: continue
            bl=bool(mit); k=max(1,round(L/3.1)) if L>1.7 else 0; u0=R.randrange(8); vb=(lambda z:(z if k and not bl else -5)); z0=max(-5 if hebe>.1 else 0,nb) if bl else (-5 if hebe>.1 else 0)
            K.add([(*p,z0),(*q,z0),(*q,eav),(*p,eav)],st,[(u0,vb(z0)),(u0+k,vb(z0)),(u0+k,vb(eav)),(u0,vb(eav))],h+(2 if mod else 0))
            if bl:
                if L>7 and top>9 and R.random()<.8: # Schornsteine auf der Brandmauer
                    d=((q[0]-p[0])/L,(q[1]-p[1])/L); nn=(-d[1]*.35,d[0]*.35); s0=L*.28; s1=L*.72; zt=top+2.1; P=[(p[0]+d[0]*s+nn[0]*g,p[1]+d[1]*s+nn[1]*g) for s,g in((s0,0),(s1,0),(s1,2),(s0,2))]; c=R.choice((hx('C08A68'),hx('D8CDB8'),hx('B87B5C')))
                    for j in range(4): K.add([(*P[j-1],eav),(*P[j],eav),(*P[j],zt),(*P[j-1],zt)],c)
                    K.add([(*x,zt) for x in P],hx('A65A3C'))
                    if dist<900:
                        for g in range(int((s1-s0)/.9)):
                            s=s0+.45+g*.9; c0=(p[0]+d[0]*s+nn[0],p[1]+d[1]*s+nn[1]); Q=[(c0[0]+x*.15,c0[1]+y*.15) for x,y in((-1,-1),(1,-1),(1,1),(-1,1))]
                            for j in range(4): K.add([(*Q[j-1],zt),(*Q[j],zt),(*Q[j],zt+.65),(*Q[j-1],zt+.65)],hx('B9603C'))
                continue
            if dist<1000 and L>5 and l>3 and not mod and h<.32 and R.random()<.8: # Markisen ueber den Laeden
                d=((q[0]-p[0])/L,(q[1]-p[1])/L); o=(d[1],-d[0]); mc=MARK[int(h*97)%6]
                for g in range(k):
                    if R.random()<.25: continue
                    s0,s1=L*(g+.08)/k,L*(g+.92)/k; A0,A1=[(p[0]+d[0]*s,p[1]+d[1]*s,3.25) for s in(s0,s1)]; C0,C1=[(p[0]+d[0]*s+o[0]*1.35,p[1]+d[1]*s+o[1]*1.35,2.65) for s in(s0,s1)]; W=[(0,-40),(6,-40),(6,-39),(0,-39)]
                    K.add([C0,C1,A1,A0],mc,W,h); K.add([A0,A1,C1,C0],mc,W,h); K.add([(C0[0],C0[1],2.42),(C1[0],C1[1],2.42),C1,C0],mc,W,h)
            if dist<1250 and L>2.2 and l>3 and not mod: # Gesims und Balkone
                d=((q[0]-p[0])/L,(q[1]-p[1])/L); o=(d[1],-d[0]); B=[(eav-.35,eav+.1,.45,hell)]+([(hoehe(2)-.12,hoehe(2)+.06,.8,hell),(hoehe(l-2)-.12,hoehe(l-2)+.06,.8,hell)] if L>5 else [])
                for zu,zo,au,c in B:
                    g=.0 if au<.5 else .5; p1=(p[0]+d[0]*g,p[1]+d[1]*g); q1=(q[0]-d[0]*g,q[1]-d[1]*g); pa=(p1[0]+o[0]*au,p1[1]+o[1]*au); qa=(q1[0]+o[0]*au,q1[1]+o[1]*au)
                    K.add([(*pa,zu),(*qa,zu),(*qa,zo),(*pa,zo)],c); K.add([(*pa,zo),(*qa,zo),(*q1,zo),(*p1,zo)],c); K.add([(*p1,zu),(*q1,zu),(*qa,zu),(*pa,zu)],c)
                    if au>.5: K.add([(*pa,zo),(*qa,zo),(*qa,zo+.85),(*pa,zo+.85)],hx('26282C'),[(0,-30),(L*6,-30),(L*6,-29),(0,-29)],h); K.add([(*qa,zo),(*pa,zo),(*pa,zo+.85),(*qa,zo+.85)],hx('26282C'),[(0,-30),(L*6,-30),(L*6,-29),(0,-29)],h)
    dc=R.choice(SCHIEFER); zc=R.choice(ZINK); inn=innen(a,1.5) if mans else None
    if inn:
        for i in range(len(a)):
            L=math.dist(a[i-1],a[i]); k=max(1,round(L/3.1)) if L>3 and len([1 for x in kante[key(a[i-1],a[i])]])<2 else 0
            K.add([(*a[i-1],eav),(*a[i],eav),(*inn[i],top),(*inn[i-1],top)],dc,[(0,-20),(k,-20),(k,-17),(0,-17)] if k else None,h)
        for lo in I:
            for i in range(len(lo)): K.add([(*lo[i-1],eav),(*lo[i],eav),(*lo[i],top),(*lo[i-1],top)],dc)
        K.flaeche(inn,I,top,zc)
    else: K.flaeche(a,I,eav,zc if l>2 else hx('A9ADA8'))
for n_,(K,anf,hb) in enumerate(hebung):
    if hb: K.hb=getattr(K,'hb',[])+[(anf,hb)]
for K in kachel.values(): K.marken=[]
for K,anf,hb in hebung: K.marken.append((anf,hb))
for K in kachel.values():
    for q,(anf,hb) in enumerate(K.marken):
        en=K.marken[q+1][0] if q+1<len(K.marken) else len(K.v)
        if hb:
            for p in range(anf,en): x,y,z=K.v[p]; K.v[p]=(x,y,z+hb)
for (i,j),k in kachel.items(): dreieck+=k.raus(f'SM_S_{i+10:02d}_{-j+10:02d}','Haus')
print('HAEUSER',len(haus),'Kacheln',len(kachel),'Dreiecke',dreieck)
# ================================================================ Boden, Strassen, Seine
B=N(); PFL,ASPH,KIES,RAS,RAS2,WAS,QUAI,WEI=[hx(x) for x in 'CFC5B4 6E7074 DCCDA8 74A84C 659A45 3E8794 DDD0B4 F0EEE6'.split()]
for i in range(39):
    for j in range(39): x,y=-3900+i*200,-3900+j*200; B.add([(x,y,.02),(x+200,y,.02),(x+200,y+200,.02),(x,y+200,.02)],PFL)
for e in rest:
    t=e['tags']; A,I=poly(e); k=None
    if t.get('leisure')=='park': k=(.035,KIES)
    elif t.get('landuse')=='grass' or t.get('natural') in('grassland',): k=(.065,RAS)
    elif t.get('leisure')=='garden': k=(.05,RAS2)
    elif t.get('natural') in('scrub','wood'): k=(.08,RAS2)
    elif t.get('landuse')=='flowerbed': k=(.10,R.choice((hx('D9548C'),hx('F0A03C'),hx('C94A4A'))))
    elif t.get('leisure')=='pitch': k=(.07,hx('B5694A'))
    elif t.get('natural')=='water' or t.get('amenity')=='fountain': k=(.13,WAS) if t.get('name')!='La Seine' else None
    if k:
        for a in A: B.flaeche(sauber(a),[],k[0],k[1]) if len(sauber(a))>2 else None
B.flaeche(fluss,inseln,.16,WAS)
BR={'motorway':16,'trunk':16,'primary':15,'secondary':12,'tertiary':10,'residential':7.5,'unclassified':7.5,'living_street':6,'pedestrian':5,'service':4.2,'footway':2,'path':2}
def strich(g,b,z,c,dz=0):
    n=len(g); P=[]
    for i in range(n):
        d=Vector(g[min(i+1,n-1)])-Vector(g[max(i-1,0)]); d=d.normalized() if d.length>1e-6 else Vector((1,0)); o=Vector((-d.y,d.x))*b/2; s=1.
        P.append((tuple(Vector(g[i])+o),tuple(Vector(g[i])-o)))
    for i in range(n-1): B.add([(*P[i][0],z),(*P[i][1],z),(*P[i+1][1],z),(*P[i+1][0],z)],c)
    return P
wasser=lambda p:drin(p,fluss) and not any(drin(p,i) for i in inseln)
strassen=[]; bruecken=[]; gehen=[]
# befahrbar fuer die Ente: Zufahrt von der Baustelle und die beiden Alleen daneben
def geo(x,y): e=(x+9.5+y-7.5)*.70710678; n=(y-7.5-x-9.5)*.70710678; return {'lon':lo0+e/ce,'lat':la0+n/111132}
for e in rest:
    if e['tags'].get('name') in('Avenue Anatole France','Avenue Pierre Loti'): e['tags']['highway']='residential'
rest.append({'type':'way','tags':{'highway':'residential','name':'Zufahrt'},'geometry':[geo(*q) for q in((127,0),(134,.6),(142,4),(149,10),(156,17),(164,24.6))]})
for e in rest:
    t=e['tags']; h=t.get('highway')
    if not h or t.get('tunnel') or t.get('indoor') or (t.get('layer') or '0').startswith('-'): continue
    h=h.replace('_link',''); g=sauber([xy(p) for p in e['geometry'] if p]); b=BR.get(h,4)
    if len(g)<2 or t.get('area')=='yes' or 'na' in t.get('name','') and 'Pont d' in t.get('name',''): continue
    if any(-316<p[0]<-172 and abs(p[1]+4)<18 for p in g): continue
    m=g[len(g)//2]
    if t.get('bridge') and (wasser(m) or any(wasser(p) for p in g)):
        b=max(b+4,5) if h!='footway' else 5; bruecken.append((g,b)); strich(g,b,.38,PFL if h=='footway' else ASPH); continue
    if h in('footway','path'): strich(g,b,.09,KIES); gehen.append(g) if math.hypot(*m)<900 else None; continue
    z=.105+.002*list(BR).index(h) if h in BR else .105; strich(g,b,z,KIES if h=='pedestrian' else ASPH)
    if h in('primary','secondary','tertiary','residential','unclassified'): strassen.append((g,b,h))
    if h in('primary','secondary','tertiary') and math.hypot(*m)<1200: # Mittelstriche
        for i in range(len(g)-1):
            L=math.dist(g[i],g[i+1]); d=((g[i+1][0]-g[i][0])/L,(g[i+1][1]-g[i][1])/L)
            for k in range(int(L/7)): s=k*7+1.5; strich([(g[i][0]+d[0]*s,g[i][1]+d[1]*s),(g[i][0]+d[0]*(s+3),g[i][1]+d[1]*(s+3))],.18,.135,WEI)
for y in(-112,): pass
B.add([(56,-48,.128),(130,-48,.128),(130,48,.128),(56,48,.128)],KIES) # Baustelle
B.add([(-64,-64,.127),(56,-64,.127),(56,64,.127),(-64,64,.127)],KIES)
bruecken.append(([(-326,-4),(-168,-4)],34))
def anbruecke(p): 
    for g,b in bruecken:
        for i in range(len(g)-1):
            a=Vector(g[i]); d=Vector(g[i+1])-a; s=max(0,min(1,(Vector(p)-a).dot(d)/max(d.length_squared,1e-6)))
            if (a+d*s-Vector(p)).length<b/2+.3: return True
    return False
for r in [fluss]+inseln: # Ufermauer, an Bruecken offen
    for i in range(len(r)):
        p,q=Vector(r[i-1]),Vector(r[i]); L=(q-p).length
        if min(p.length,q.length)>2600 or L>1500: continue
        n=max(1,int(L/4)); lauf=None
        for k in range(n+1):
            c=k<n and not anbruecke(tuple(p.lerp(q,(k+.5)/n)))
            if c and lauf is None: lauf=k
            if not c and lauf is not None:
                a,b=tuple(p.lerp(q,lauf/n)),tuple(p.lerp(q,k/n)); lauf_=lauf; lauf=None; d=(Vector(b)-Vector(a)).normalized()*.35; o=(-d.y,d.x)
                Z=[(a[0]-o[0],a[1]-o[1]),(b[0]-o[0],b[1]-o[1]),(b[0]+o[0],b[1]+o[1]),(a[0]+o[0],a[1]+o[1])]; B.add([(*Z[0],0),(*Z[1],0),(*Z[1],1),(*Z[0],1)],QUAI); B.add([(*Z[2],0),(*Z[3],0),(*Z[3],1),(*Z[2],1)],QUAI); B.add([(*x,1) for x in Z],QUAI)
                if math.hypot(*a)<1400: fest.append((a,b))
for g,b in bruecken[:-1]:
    n=len(g)
    for s in(1,-1):
        P=[]
        for i in range(n): d=(Vector(g[min(i+1,n-1)])-Vector(g[max(i-1,0)])).normalized(); P.append((g[i][0]-d.y*s*b/2,g[i][1]+d.x*s*b/2))
        for i in range(n-1):
            if wasser(((P[i][0]+P[i+1][0])/2,(P[i][1]+P[i+1][1])/2)):
                for k in(0,1): x,y=(P[i],P[i+1])[::1-2*k]; B.add([(*x,-.2),(*y,-.2),(*y,1.3),(*x,1.3)],QUAI)
                if math.hypot(*P[i])<1400 and b>4 and not any(g2 is not g and any(math.dist(P[i],p)<b2/2+3 for p in g2) for g2,b2 in bruecken): fest.append((P[i],P[i+1]))
for s in(1,-1): fest.append(((-324,-4+s*16.6),(-170,-4+s*16.6)))
B.anlegen(); alt=B; B=N()
for f in alt.f:
    P=[]; 
    for i in f:
        p=tuple(round(x,3) for x in alt.v[i])
        if not P or math.dist(p,P[-1])>.004: P.append(p)
    if len(P)>1 and math.dist(P[0],P[-1])<=.004: P.pop()
    for i in range(1,len(P)-1):
        t=(P[0],P[i],P[i+1]); a=(Vector(t[1])-Vector(t[0])).cross(Vector(t[2])-Vector(t[0])).length
        if a>2e-3*max(math.dist(t[0],t[1]),math.dist(t[1],t[2]),math.dist(t[0],t[2])): B.add(list(t),alt.c[f[0]])
print('BODEN',B.raus('SM_P_Boden','Grund'),'Bruecken',len(bruecken))
# ================================================================ Karte fuer das Spiel (Dezimeter, Y fuer Unreal gespiegelt)
frei=lambda p:not any(x0<p[0]<x1 and y0<p[1]<y1 for x0,x1,y0,y1 in(WEG[0],WEG[1],WEG[3])) and not wasser(p) and not(abs(p[1]+4)<19 and -330<p[0]<-165)
baum=[p for p in(xy(e) for e in lade('baeume')) if math.hypot(*p)<1320 and frei(p)]
lampe=[]
for g,b,h in strassen:
    s=12
    for i in range(len(g)-1):
        L=math.dist(g[i],g[i+1]); d=((g[i+1][0]-g[i][0])/L,(g[i+1][1]-g[i][1])/L)
        while s<L:
            k=1 if len(lampe)%2 else -1; p=(g[i][0]+d[0]*s-d[1]*k*(b/2+.7),g[i][1]+d[1]*s+d[0]*k*(b/2+.7)); s+=28
            if math.hypot(*p)<800 and frei(p): lampe.append(p)
        s-=L
wiesen=[]; beete=[]; teiche=[]
for e in rest:
    t=e['tags']; A,_=poly(e)
    for a in A:
        a=sauber(a)
        if len(a)<3 or math.hypot(*a[0])>950: continue
        if t.get('landuse')=='grass' or t.get('leisure')=='garden' or t.get('natural') in('scrub','wood','grassland'): wiesen.append((a,t.get('natural')in('scrub','wood')))
        elif t.get('landuse')=='flowerbed': beete.append(a)
        elif (t.get('natural')=='water' or t.get('amenity')=='fountain') and abs(fl(a))<9000: teiche.append(a)
def streu(a,je,mx):
    n=min(mx,int(abs(fl(a))/je+R.random())); xs=[p[0] for p in a]; ys=[p[1] for p in a]; q=[]; v=0
    while len(q)<n and v<n*6:
        v+=1; p=(R.uniform(min(xs),max(xs)),R.uniform(min(ys),max(ys)))
        if drin(p,a) and frei(p): q.append(p)
    return q
gras=[]; busch=[]; blume=[]; ente=[]; stein=[]
for a,wild in wiesen:
    gras+=streu(a,7,1400); busch+=streu(a,28 if wild else 260,120); blume+=streu(a,120 if wild else 75,140)
    if wild or abs(fl(a))>300:
        for i in range(len(a)): # Straeucher und Blumen am Wegrand
            if R.random()<.45: q=Vector(a[i]).lerp(Vector((sum(p[0] for p in a)/len(a),sum(p[1] for p in a)/len(a))),.06); (busch if R.random()<.4 else blume).append(tuple(q))
for a in beete: blume+=streu(a,.7,260)
for a in teiche:
    ente+=streu(a,140,7)
    if any(abs(p[1])<115 and -150<p[0]<60 or p[0]<-330 for p in a) :
        for i in range(len(a)):
            if R.random()<.6: stein.append(a[i])
            if R.random()<.5: busch.append((a[i][0]+R.uniform(-2,2),a[i][1]+R.uniform(-2,2)))
gut=lambda l:[p for p in l if frei(p) or l is ente]; busch,blume,stein=[ [p for p in l if frei(p) and not any(drin(p,t) for t in teiche)] for l in(busch,blume,stein)]
print('NATUR Gras',len(gras),'Buesche',len(busch),'Blumen',len(blume),'Enten',len(ente),'Steine',len(stein))
bank=[(p[0]+1.6,p[1]) for i,p in enumerate(baum) if i%6==0 and abs(p[1])<115 and -560<p[0]<840]
def routen(w,minl,zahl,rad):
    w=[g for g in w if math.hypot(*g[0])<rad or math.hypot(*g[-1])<rad]; an=defaultdict(list); weg=set(); r=[]
    for i,g in enumerate(w): an[g[0]].append((i,1)); an[g[-1]].append((i,-1))
    for i in sorted(range(len(w)),key=lambda i:-len(w[i])*0-sum(math.dist(w[i][k],w[i][k+1]) for k in range(len(w[i])-1))):
        if i in weg: continue
        weg.add(i); c=list(w[i])
        for seite in(0,1):
            while True:
                a,b=Vector(c[-2]),Vector(c[-1]); best=None
                for j,s in an[c[-1]]:
                    if j in weg: continue
                    g=w[j][::s]; x=(Vector(g[1])-Vector(g[0])).normalized().dot((b-a).normalized())
                    if x>.5 and (best is None or x>best[0]): best=(x,j,g)
                if not best or len(c)>220: break
                weg.add(best[1]); c+=best[2][1:]
            c=c[::-1]
        L=sum(math.dist(c[k],c[k+1]) for k in range(len(c)-1))
        if L>minl: r.append((L,c))
    r.sort(key=lambda x:-x[0]); return [c for L,c in r[:zahl]]
def strasse(p,r): # steht mitten auf einer Fahrbahn
    for g,b,h in strassen:
        for i in range(len(g)-1):
            ax,ay=g[i]; dx,dy=g[i+1][0]-ax,g[i+1][1]-ay; s=max(0,min(1,((p[0]-ax)*dx+(p[1]-ay)*dy)/max(dx*dx+dy*dy,1e-6)))
            if math.hypot(ax+dx*s-p[0],ay+dy*s-p[1])<b/2+r: return True
    return False
vor=(len(lampe),len(baum),len(bank)); lampe=[p for p in lampe if not strasse(p,.45)]; nah=lambda p:math.hypot(*p)<800; baum=[p for p in baum if not nah(p) or not strasse(p,.3)]; bank,busch,stein,blume,gras=[[p for p in l if not nah(p) or not strasse(p,.3)] for l in(bank,busch,stein,blume,gras)]
print('KARTE geraeumt Lampen',vor[0]-len(lampe),'Baeume',vor[1]-len(baum),'Baenke',vor[2]-len(bank),'nahe der Ente',[tuple(round(x,1) for x in p) for p in lampe if 120<p[0]<215 and 0<p[1]<40])
auto=routen([g for g,b,h in strassen if h!='residential'],350,22,1100); fuss=routen(gehen,120,44,650)
dm=lambda p:struct.pack('<hh',max(-32000,min(32000,round(p[0]*10))),max(-32000,min(32000,round(-p[1]*10))))
o=b''; 
fern=[]
for i in range(-38,39):
    for j in range(-38,39):
        p=(i*100+R.uniform(-6,6),j*100+R.uniform(-6,6)); d=math.hypot(*p)
        if 1960<d<3700 and not wasser(p) and not any(wasser((p[0]+a,p[1]+b)) for a in(-65,65) for b in(-65,65)) and math.dist(p,(283,4744))>620 and math.dist(p,(2695,155))>90: fern.append(p)
for l in(baum,lampe,bank,fern,gras,busch,blume,ente,stein): o+=struct.pack('<i',len(l))+b''.join(dm(p) for p in l)
o+=struct.pack('<i',len(fest))+b''.join(dm(a)+dm(b) for a,b in fest)
for rr in(auto,fuss,[boot]):
    o+=struct.pack('<i',len(rr))
    for r in rr: o+=struct.pack('<i',len(r))+b''.join(dm(p) for p in r)
o+=struct.pack('<i',len(bruecken))
for g,b in bruecken: o+=struct.pack('<ii',len(g),int(b*10))+b''.join(dm(p) for p in g)
o+=struct.pack('<iii',GN,GS,G0)+b''.join(struct.pack('<%dh'%GN,*[int(z*100+.5) for z in zeile]) for zeile in GH)
os.makedirs('D:/BuildTheEiffel/Content/Karte',exist_ok=True); open('D:/BuildTheEiffel/Content/Karte/paris.bin','wb').write(o)
print('KARTE Baeume',len(baum),'Fern',len(fern),'Lampen',len(lampe),'Baenke',len(bank),'Kanten',len(fest),'Autos',[len(r) for r in auto][:5],'Fuss',len(fuss),'Boot',boot[0],boot[-1],len(o))
# Leben auf den Gehwegen (1.8): Kiosk, Litfasssaeule, Cafe, Kuebel, Marktstand, Raeder, Muelltonnen. Eigene Zufallszahlen, damit der Rest gleich bleibt
Q=random.Random(18); STR=strassen; strassen=[x for x in STR if any(math.hypot(*p)<900 for p in x[0])]; Zd=defaultdict(list); Zf=defaultdict(list)
for l,r in((baum,1.1),(lampe,.5),(bank,1.0),(busch,.6)):
    for p in l: Zd[int(p[0]//10),int(p[1]//10)].append((p[0],p[1],r))
for a,b in fest:
    n=max(1,int(math.dist(a,b)/4))
    for i in range(n+1): q=(a[0]+(b[0]-a[0])*i/n,a[1]+(b[1]-a[1])*i/n); Zf[int(q[0]//10),int(q[1]//10)].append((a,b))
def rand_ab(p):
    m=99
    for i in(-1,0,1):
        for j in(-1,0,1):
            for a,b in Zf[int(p[0]//10)+i,int(p[1]//10)+j]:
                dx,dy=b[0]-a[0],b[1]-a[1]; s=max(0,min(1,((p[0]-a[0])*dx+(p[1]-a[1])*dy)/max(dx*dx+dy*dy,1e-6))); m=min(m,math.hypot(a[0]+dx*s-p[0],a[1]+dy*s-p[1]))
    return m
def leer(p,r): return all(math.hypot(x-p[0],y-p[1])>r+q for i in(-1,0,1) for j in(-1,0,1) for x,y,q in Zd[int(p[0]//10)+i,int(p[1]//10)+j])
GRO={0:1.55,1:.8,2:2.9,3:.8,4:1.6,5:1.1,6:.6}; leben=[]
def setze(n,p,w): leben.append((n,p[0],p[1],w)); Zd[int(p[0]//10),int(p[1]//10)].append((p[0],p[1],GRO[n]))
for g,b,h in strassen:
    rest_=0
    for i in range(len(g)-1):
        L=math.dist(g[i],g[i+1]); d=((g[i+1][0]-g[i][0])/L,(g[i+1][1]-g[i][1])/L); s=rest_
        while s<L:
            for se in(-1,1):
                n=Q.choices((0,1,2,3,4,5,6),(5,8,26,24,5,16,16))[0]; ab=b/2+GRO[n]*(.62 if n in(2,4) else 1)+.55; p=(g[i][0]+d[0]*s-d[1]*se*ab,g[i][1]+d[1]*s+d[0]*se*ab); w=math.degrees(math.atan2(-d[0]*se,d[1]*se))
                if math.hypot(*p)>850 or (-75<p[0]<175 and abs(p[1])<85) or (-335<p[0]<-150) or not frei(p) or strasse(p,GRO[n]*(.6 if n in(2,4) else .9)) or not leer(p,GRO[n]): continue
                e=rand_ab(p)
                if e<GRO[n]*(.55 if n==2 else .9)+.15 or (n==2 and e>6): continue
                if n==2 and any(strasse((p[0]+d[0]*t,p[1]+d[1]*t),.7) or rand_ab((p[0]+d[0]*t,p[1]+d[1]*t))<.9 for t in(-2.6,2.6)): continue
                setze(n,p,w)
            s+=Q.uniform(7,15)
        rest_=s-L
for i,p in enumerate(bank):
    q=(p[0],p[1]+1.7)
    if i%3==0 and leer(q,.4) and frei(q) and not strasse(q,.4): setze(6,q,90 if p[1]>0 else -90)
open('D:/BuildTheEiffel/Content/Karte/leben.bin','wb').write(struct.pack('<i',len(leben))+b''.join(struct.pack('<hhhh',n,round(x*10),round(-y*10),round(-w*10)%3600) for n,x,y,w in leben)); strassen=STR
print('KARTE Leben',len(leben),[sum(1 for l in leben if l[0]==k) for k in range(7)])
# ferne Dachlandschaft
F=N()
for i in range(3):
    for j in range(3):
        for s in(0,1):
            x=-34+i*33+R.uniform(-2,2); y=-40+j*33+s*13; bx,by=14,6; e=hoehe(R.choice((5,6,6,7))); c=R.choice(STEIN); q=[(x-bx,y-by),(x+bx,y-by),(x+bx,y+by),(x-bx,y+by)]
            for k in range(4): L=math.dist(q[k-1],q[k]); F.add([(*q[k-1],0),(*q[k],0),(*q[k],e),(*q[k-1],e)],c,[(0,0),(round(L/3.1),0),(round(L/3.1),e),(0,e)],R.random())
            w=[(x-bx+1.5,y-by+1.5),(x+bx-1.5,y-by+1.5),(x+bx-1.5,y+by-1.5),(x-bx+1.5,y+by-1.5)]; d=R.choice(SCHIEFER)
            for k in range(4): F.add([(*q[k-1],e),(*q[k],e),(*w[k],e+3),(*w[k-1],e+3)],d)
            F.add([(*p,e+3) for p in w],R.choice(ZINK))
print('FERN',F.raus('SM_P_Fern','Haus'))
# Uebersicht von oben und schraeg
sc=bpy.context.scene; sc.render.engine='BLENDER_WORKBENCH'; s=sc.display.shading; s.light='STUDIO'; s.color_type='VERTEX'; s.show_cavity=False; sc.render.resolution_x,sc.render.resolution_y=1500,900; sc.view_settings.exposure=1
cam=bpy.data.objects.new('K',bpy.data.cameras.new('K')); sc.collection.objects.link(cam); sc.camera=cam; cam.data.clip_end=9000; bpy.data.objects['SM_P_Fern'].hide_render=True
for n,p,z,o in(('stadt_oben',(100,0,4000),(100,.1,0),2700),('stadt_schraeg',(-420,520,330),(0,0,0),0)):
    cam.data.type='ORTHO' if o else 'PERSP'; cam.data.ortho_scale=o or 1; cam.data.lens=28; cam.location=p; cam.rotation_euler=(Vector(z)-Vector(p)).to_track_quat('-Z','Y').to_euler(); sc.render.filepath=D+n+'.png'; bpy.ops.render.render(write_still=True)
print('FERTIG')
