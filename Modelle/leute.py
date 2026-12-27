# Franzoesische Bauarbeiter um 1887: Beret, Schnurrbart, Weste, rote Leibbinde, Halstuch. Meter, Blick nach +X
q=open('D:/BuildTheEiffel/Modelle/modelle.py',encoding='utf8').read(); exec(q[:q.index('# ---------------------------------------------------------------- Block')])
HA,HEMD,WESTE,HOSE,BINDE,STIEFEL,BART,BERET=[hx(x) for x in 'EDB48E F7F4EC 3B3F4C 41608C B8322B 4A3324 4A2E1C 232A3D'.split()]
def tuch(m): # weiss, wird je Spieler gefaerbt
    m.ring((0,0,1.335),.135,.055,WEISS,flach=.8,seg=24); m.ball((.15,.0,1.30),.05,WEISS,(.8,1,.8),2)
    for s in(1,-1): m.ball((.165,s*.045,1.215),.05,WEISS,(.45,.6,1.7),2,rot=(s*.35,0,0))
def rumpf(m):
    m.ball((-.005,0,1.075),.262,HEMD,(.82,1.03,1.04),4)
    for i in range(3): m.ball((.209-.006*i,0,1.0+i*.075),.014,hx('C9BFA8'),sub=1)
    m.ring((0,0,.865),.20,.062,BINDE,flach=.95,seg=28); m.ball((.03,-.225,.76),.06,BINDE,(.5,.35,1.7),2); m.ball((0,0,.80),.215,HOSE,(.9,1,.72),3)
    m.zyl((0,0,1.36),.075,.12,HA,seg=16,bev=0); m.ball((.01,0,1.53),.178,HA,(.96,.95,1.03),3)
    m.ball((.187,0,1.515),.042,hx('E39A77'),(1,1,.9),2)
    for s in(1,-1):
        m.ball((.158,s*.062,1.562),.021,DUNKEL,(.6,1,1.35),2); m.stab((.165,s*.035,1.612),(.150,s*.10,1.606),.011,BART,6)
        m.ball((.168,s*.045,1.463),.043,BART,(.65,1.45,.62),2,rot=(s*-.25,0,0)); m.ball((.150,s*.112,1.478),.024,BART,(.7,1.2,.8),2,rot=(s*.6,0,0)); m.ball((0,s*.172,1.525),.036,HA,(.7,.45,1),2)
        m.ball((-.02,s*.150,1.565),.05,BART,(1,.4,1.1),2); m.ball((.14,s*.09,1.50),.028,hx('E9A081'),(.5,1,.8),2)
    m.ball((-.05,0,1.57),.165,BART,(.85,1.02,.85),2)
    m.ball((-.015,.035,1.675),.225,BERET,(1,1.06,.36),3,rot=(.16,0,0)); m.ring((0,0,1.625),.158,.018,BERET,seg=24); m.zyl((-.01,.03,1.765),.011,.05,BERET,seg=6,bev=0)
def hand(m,c,s=1,g=1): # runder Knubbel ohne Finger
    x,y,z=c; m.ball((x,y,z-.012*g),.074*g,HA,(1,.92,1.12),3)
def arm(m,s=1):
    m.ball((0,0,-.01),.085,HEMD,(1,.95,1.05),2); m.stab((0,0,0),(0,0,-.25),.066,HEMD,14); m.ring((0,0,-.27),.052,.030,HEMD,seg=16); m.stab((0,0,-.26),(0,0,-.43),.045,HA,12); hand(m,(0,0,-.49),s)
def bein(m):
    m.stab((0,0,.02),(0,0,-.62),.088,HOSE,14); m.ball((0,0,0),.092,HOSE,sub=2); m.ring((0,0,-.60),.075,.028,HOSE,seg=16); m.zyl((0,0,-.67),.066,.14,STIEFEL,seg=14,bev=.01); m.ball((.05,0,-.735),.085,STIEFEL,(1.45,.95,.66),2); m.ball((.05,0,-.768),.082,DUNKEL,(1.45,.95,.22),2)
def hammer(m,c):
    x,y,z=c; m.stab((x,y,z-.13),(x,y,z+.30),.017,HOLZ,10); m.zyl((x+.01,y,z+.31),.042,.17,STAHL,'X',seg=16,bev=.008); m.zyl((x+.08,y,z+.31),.05,.04,DUNKEL,'X',seg=16,bev=.006)
def klein(m): # Punkte oberhalb der Huefte: Bauch breiter, Kopf groesser, alles tiefer
    for v in m.bm.verts:
        x,y,z=v.co
        if z>1.33: v.co=(x*1.28,y*1.28,.80+(z-1.33)*1.22)
        else: b=1.26; v.co=(x*b*1.08,y*b,.30+(z-.62)*.72)
m=M(); rumpf(m); klein(m); fertig('SM_F_Rumpf',m)
m=M(); tuch(m); klein(m); fertig('SM_F_Tuch',m)
def karm(m):
    for v in m.bm.verts:
        x,y,z=v.co; k=1.45 if z<-.42 else 1.15; v.co=(x*k,y*k,z*.80 if z>-.43 else -.344+(z+.43)*1.45)
m=M(); arm(m); karm(m); fertig('SM_F_Arm',m)
def kbein(m):
    for v in m.bm.verts:
        x,y,z=v.co; v.co=(x*1.22,y*1.28,z*.46) if z>-.62 else (x*1.22,y*1.28,-.285+(z+.62)*.82)
m=M(); bein(m); kbein(m); fertig('SM_F_Bein',m)
GOLD=hx('E8B530'); MESSING=hx('C9973B')
def zeug(n): # Griff im Ursprung, Stiel nach oben, Schlagseite +X
    m=M()
    if n==0: hammer(m,(0,0,0))
    if n==1: m.stab((0,0,-.16),(0,0,.44),.021,HOLZ,12); m.box((.01,0,.45),(.26,.12,.12),STAHL,.02); m.box((.145,0,.45),(.02,.125,.125),GRAU,.01)
    if n==2:
        for s in(1,-1): m.stab((0,s*.028,-.16),(0,s*-.004,.16),.013,DUNKEL,10); m.stab((0,s*-.004,.16),(.0,s*.045,.28),.014,STAHL,10); m.stab((0,s*.045,.28),(0,s*.018,.38),.014,STAHL,10)
        m.zyl((0,0,.16),.026,.05,GRAU,'X',seg=14,bev=.004); m.zyl((0,0,.40),.020,.10,hx('FF7A1E'),seg=12,mat=1,bev=.004); m.ball((0,0,.46),.036,hx('FF7A1E'),(1,1,.7),2,mat=1)
    if n==3: m.stab((0,0,-.18),(0,0,.32),.020,ROT,10); m.box((0,0,.37),(.05,.10,.12),STAHL,.012); m.box((.0,.045,.47),(.05,.035,.12),STAHL,.01); m.box((0,-.045,.47),(.05,.035,.12),STAHL,.01); m.zyl((0,-.065,.38),.02,.05,MESSING,'Y',seg=12)
    if n==4:
        m.zyl((.0,0,0),.034,.17,DUNKEL,seg=16); m.zyl((.05,0,.13),.062,.36,TUERKIS,'X',seg=20,bev=.02); m.zyl((.27,0,.13),.034,.12,STAHL,'X',seg=16); m.zyl((.36,0,.13),.022,.12,GRAU,'X',seg=12); m.ring((.13,0,.13),.064,.010,MESSING,'X',seg=22); m.ring((-.03,0,.13),.064,.010,MESSING,'X',seg=22); m.stab((-.02,0,-.08),(-.16,0,-.22),.018,DUNKEL,10)
    if n==5: m.stab((0,0,-.14),(0,0,.24),.020,MESSING,12); m.stab((0,0,.24),(.14,0,.36),.014,MESSING,10); m.zyl((.165,0,.38),.018,.07,STAHL,'X',seg=12,rot=(0,-.7,0)); m.ball((.225,0,.43),.034,hx('5CC8FF'),(1.9,1,1),2,mat=1,rot=(0,-.7,0)); m.stab((0,.02,-.12),(-.12,.03,-.30),.012,ROT,8); m.stab((0,-.02,-.12),(-.12,-.03,-.30),.012,BLAU,8)
    if n==6: m.stab((0,0,-.13),(0,0,.30),.018,hx('5A3520'),12); m.zyl((.01,0,.31),.05,.19,GOLD,'X',seg=20,bev=.01); m.zyl((.10,0,.31),.06,.04,hx('FFD769'),'X',seg=20,bev=.008); m.ring((0,0,.24),.022,.010,GOLD,seg=16); m.ring((0,0,-.10),.021,.009,GOLD,seg=16)
    return m
for n in range(7): fertig(f'SM_Z_{n}',zeug(n))
# Arbeiter der Werke in einem Stueck, Arme zum Anpacken nach vorn
m=M(); rumpf(m); m.ring((0,0,1.335),.135,.055,hx('C9402F'),flach=.8,seg=24); m.ball((.15,0,1.30),.05,hx('C9402F'),(.8,1,.8),2); klein(m)
for s_ in(1,-1):
    g=M(); arm(g,s_); karm(g); g.bm.transform(lage((0,s_*.345,.72),(0,-1.35-(.45 if s_>0 else 0),0))); me=bpy.data.meshes.new('t'); g.bm.to_mesh(me); m.bm.from_mesh(me)
    g=M(); bein(g); kbein(g); g.bm.transform(lage((0,s_*.135,.425),(0,s_*.1,0))); me=bpy.data.meshes.new('t'); g.bm.to_mesh(me); m.bm.from_mesh(me)
fertig('SM_F_Ganz',m)
# Haende aus eigener Sicht: Handgelenk im Ursprung, Unterarm nach hinten, kleine runde Knubbel
def ich(mitHammer):
    m=M(); m.stab((-.30,0,-.05),(-.10,0,-.01),.060,HEMD,18); m.ring((-.12,0,-.015),.050,.026,HEMD,'X',seg=22); m.stab((-.13,0,-.016),(-.02,0,0),.042,HA,16)
    m.ball((.035,.004 if mitHammer else 0,.004),.064,HA,(1.12,.98,.94),4)
    return m
fertig('SM_F_HandR',ich(True)); fertig('SM_F_HandL',ich(False))
i=q.index('# ---------------------------------------------------------------- Ausgabe'); j=q.index("print('FARBE'"); exec(q[i:j]); print('LEUTE',{o.name:sum(len(p.vertices)-2 for p in o.data.polygons) for o in L})
k=q.index('# Uebersicht'); e=q.index("blatt('blatt_maschinen.png'"); exec(q[k:e]); s.show_shadows=False; sc.render.resolution_x,sc.render.resolution_y=1600,900; sc.view_settings.exposure=1
N={o.name:o for o in L}
for o in L: o.hide_render=True
def kopie(n,p,r=(0,0,0),f=1):
    o=bpy.data.objects.new('k',N[n].data); sc.collection.objects.link(o); o.location=p; o.rotation_euler=r; o.scale=(f,f,f); return o
for d,w in((0,.3),(1.1,1.3)): kopie('SM_F_Ganz',(0,d,0),(0,0,w))
kopie('SM_F_Rumpf',(0,2.2,0)); kopie('SM_F_Tuch',(0,2.2,0))
for s_ in(1,-1): kopie('SM_F_Arm',(0,2.2+s_*.345,.72),(s_*.22,0,0)); kopie('SM_F_Bein',(0,2.2+s_*.135,.425))
kopie('SM_F_HandR',(0,3.3,1.0),(0,0,.9),2); kopie('SM_F_HandL',(0,3.3,.5),(0,.5,-.6),2)
[kopie(f'SM_Z_{n}',(0,-.3+n*.62,1.75),(0,0,.7),1.2) for n in range(7)]; cam.data.ortho_scale=4.6; cam.location=(12,1.65,3.5); cam.rotation_euler=(Vector((0,1.65,.9))-cam.location).to_track_quat('-Z','Y').to_euler(); sc.render.filepath='D:/BuildTheEiffel/Modelle/blatt_leute.png'; bpy.ops.render.render(write_still=True); s.show_shadows=False
for o in sc.objects:
    if o.type=='MESH': o.hide_render=True
sc.render.film_transparent=True; sc.render.resolution_x=sc.render.resolution_y=160; sc.view_settings.view_transform='Standard'
for n in range(7):
    o=N[f'SM_Z_{n}']; o.hide_render=False; o.location=(0,0,0); o.rotation_euler=(.55,0,0); bpy.context.view_layer.update(); P=[o.matrix_world@Vector(c) for c in o.bound_box]; mi=sum(P,Vector())/8; d=Vector((.8,-1,.45)).normalized(); cam.location=mi+d*9; cam.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler(); cam.data.ortho_scale=1.12*max((a-b).length for a in P for b in P); sc.render.filepath=f'D:/BuildTheEiffel/Modelle/bilder/B_Z{n}.png'; bpy.ops.render.render(write_still=True); o.hide_render=True
print('FERTIG')
