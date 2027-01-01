# Geraete der Baustelle: Foerderband, Weiche, Karren, Schleuder, Drohnennest, Strom, Fitnessecke, grosser Kran. Meter, +X vorn
q=open('D:/BuildTheEiffel/Modelle/modelle.py',encoding='utf8').read(); exec(q[:q.index('# ---------------------------------------------------------------- Block')])
SP=Matrix.Diagonal((1,-1,1,1)); GUMMI,GUMMI2,EISEN,LACK,LACK2,ROTL=[hx(x) for x in '34373B 4A4E54 3A3E44 F0A91E 2E7F86 D8482F'.split()]; LICHT=hx('FFE08A'); GRN=hx('66E07A')
m=M() # 1 m Band, Lauffläche bei .42
m.box((0,0,.38),(1.0,.92,.08),GUMMI,0)
for s in(-1,1): m.box((0,s*.52,.38),(1.0,.12,.2),LACK,.02); m.box((0,s*.585,.38),(1.0,.02,.05),EISEN,0); m.stab((0,s*.5,0),(0,s*.5,.32),.045,EISEN,8); m.box((0,s*.5,.02),(.22,.18,.04),EISEN,0)
for x in(-.25,.25): m.zyl((x,0,.27),.06,.9,STAHL,'Y',seg=10,bev=0)
m.stab((0,-.5,.14),(0,.5,.14),.03,EISEN,6); fertig('SM_G_Band',m)
def bogen(m,s,r0,r1,z0,z1,col,n=14): # Viertelkreis: herein ueber -X, hinaus ueber die Seite s
    b=bmesh.new(); V=[]
    for i in range(n+1):
        a=i/n*pi/2; V.append([b.verts.new((-1+r*sin(a),s-s*r*cos(a),z)) for r,z in((r0,z0),(r1,z0),(r1,z1),(r0,z1))])
    for i in range(n):
        for k in range(4): b.faces.new((V[i][k],V[i][(k+1)%4],V[i+1][(k+1)%4],V[i+1][k]))
    b.faces.new(V[0]); b.faces.new(V[-1]); bmesh.ops.recalc_face_normals(b,faces=b.faces[:]); m.add(b,col)
for name,s in(('L',1),('R',-1)): # links und rechts herum
    m=M(); bogen(m,s,.54,1.46,.34,.42,GUMMI); bogen(m,s,.42,.54,.28,.48,LACK); bogen(m,s,1.46,1.58,.28,.48,LACK); bogen(m,s,.40,.42,.355,.405,EISEN); bogen(m,s,1.58,1.60,.355,.405,EISEN)
    P=lambda r,a,z:(-1+r*sin(a),s-s*r*cos(a),z)
    for i in range(6): a=(i+.5)/6*pi/2; m.stab(P(.5,a,.27),P(1.5,a,.27),.055,STAHL,8)
    for a in(.16,pi/4,pi/2-.16):
        for r in(.5,1.5): m.stab(P(r,a,0),P(r,a,.32),.045,EISEN,8); m.box(P(r,a,.02),(.2,.2,.04),EISEN,0)
        m.stab(P(.5,a,.14),P(1.5,a,.14),.03,EISEN,6)
    fertig('SM_G_Kurve'+name,m)
m=M(); m.zyl((0,0,.36),.2,1.0,STAHL,'Y',seg=20); m.box((0,.86,.42),(.7,.5,.6),LACK2,.05); m.zyl((0,1.2,.42),.2,.3,EISEN,'Y',seg=18); m.box((0,.86,.78),(.3,.3,.14),EISEN,.03); m.ball((0,.86,.9),.07,LICHT,mat=1,sub=2); fertig('SM_G_Motor',m)
m=M() # Weiche: Tor ueber dem Band
for s in(-1,1): m.box((0,s*.85,.9),(.4,.16,1.8),LACK2,.03)
m.box((0,0,1.75),(.7,2.1,.45),LACK2,.06); m.box((.36,0,1.75),(.03,1.2,.26),GUMMI,0); [m.ball((.38,(i-1)*.36,1.75),.09,(ROTL,LICHT,GRN)[i],mat=1,sub=2) for i in range(3)]; m.stab((0,.5,1.5),(0,.5,.62),.04,STAHL); m.box((.1,.2,.62),(.1,.9,.16),LACK,.03,(0,0,.5)); fertig('SM_G_Weiche',m)
m=M() # Elektrokarren
m.box((0,0,.45),(2.7,1.3,.2),LACK,.05); m.box((-.35,0,.6),(1.8,1.2,.08),HOLZ,0); m.box((1.05,0,.85),(.5,1.2,.7),LACK,.1); m.box((1.32,0,.8),(.04,.9,.2),EISEN,0); [m.ball((1.33,s*.42,.95),.1,LICHT,mat=1,sub=2) for s in(-1,1)]

m.stab((.8,0,1.1),(.55,0,1.45),.03,EISEN); m.ring((.55,0,1.47),.18,.03,EISEN,seg=16,rot=(0,-.5,0)); m.stab((-1.3,-.6,.5),(-1.3,-.6,1.2),.03,EISEN); m.stab((-1.3,.6,.5),(-1.3,.6,1.2),.03,EISEN); m.stab((-1.3,-.6,1.2),(-1.3,.6,1.2),.03,EISEN); fertig('SM_G_Karren',m)
# Wheels have their actual hub as origin; the runtime rolls these about local Y.
m=M(); m.zyl((0,0,0),.3,.20,GUMMI,'Y',seg=24,bev=.025)
for s in(-1,1):
    m.zyl((0,s*.11,0),.13,.04,LACK2,'Y',seg=18,bev=0)
    for i in range(5):
        a=i*2*pi/5; m.zyl((.075*cos(a),s*.133,.075*sin(a)),.015,.014,STAHL,'Y',seg=8,bev=0)
fertig('SM_G_KarrenRad',m)
m=M() # Druckluftschleuder: Sockel, Drehpunkt bei z 1.5
m.zyl((0,0,.15),1.5,.3,EISEN,seg=28); m.zyl((0,0,.5),.9,.5,LACK2,seg=24)
for s in(-1,1): m.box((0,s*.62,1.15),(.7,.18,1.3),LACK,.06); m.zyl((0,s*.75,1.5),.2,.14,EISEN,'Y',seg=16)
m.zyl((-1.3,0,.95),.42,1.6,ROTL,'Y',seg=20,bev=.1); m.stab((-1.2,0,1.1),(-.5,0,1.3),.07,EISEN); fertig('SM_G_Schleuder',m)
m=M(); m.zyl((.9,0,0),.34,2.9,STAHL,'X',seg=22); m.zyl((2.3,0,0),.42,.3,LACK,'X',seg=22); m.zyl((-.6,0,0),.46,.7,LACK2,'X',seg=22,bev=.08); m.zyl((2.46,0,0),.27,.02,GUMMI,'X',seg=18,bev=0); fertig('SM_G_Rohr',m)
m=M() # Drohnennest: Regal mit Landeplaetzen, frei nach dem Taubenschlag
for x in(-1.6,1.6):
    for y in(-1.6,1.6): m.stab((x,y,0),(x,y,3.4),.09,LACK2)
for z in(1.5,3.3): m.box((0,0,z),(3.8,3.8,.14),hx('E9DCC0'),.03); [(m.zyl((x,y,z+.08),.62,.03,LACK,seg=24,bev=0),m.zyl((x,y,z+.1),.48,.03,GUMMI2,seg=24,bev=0)) for x in(-.95,.95) for y in(-.95,.95)]
m.box((0,0,.5),(2.2,2.2,1),LACK2,.08); m.box((1.12,0,.55),(.03,1.2,.5),GUMMI,0); m.stab((1.6,1.6,3.4),(1.6,1.6,4.6),.04,EISEN); m.ball((1.6,1.6,4.65),.1,ROTL,mat=1,sub=2); fertig('SM_G_Nest',m)
m=M() # Stromaggregat, Schwungrad bei (1.3, 1.05, 1.1)
m.box((0,0,.2),(3.6,1.9,.3),EISEN,.04); m.box((-.5,0,1.05),(2.2,1.5,1.4),LACK,.12); [m.box((-1.2+i*.24,.76,1.1),(.12,.03,.8),GUMMI,0) for i in range(6)]; m.zyl((1.2,.1,1.1),.5,1.2,LACK2,'Y',seg=24,bev=.08); m.zyl((-1.1,0,2.1),.13,.9,EISEN,seg=12); m.zyl((-1.1,0,2.6),.2,.12,EISEN,seg=12)
m.box((.35,-.8,1.3),(.5,.06,.4),GUMMI2,.02); m.ball((.25,-.84,1.36),.06,GRN,mat=1,sub=2); m.ball((.45,-.84,1.36),.06,LICHT,mat=1,sub=2); fertig('SM_G_Strom',m)
m=M(); m.ring((0,0,0),.72,.11,ROTL,'Y',seg=32); m.zyl((0,0,0),.16,.24,EISEN,'Y',seg=14); [m.stab((0,0,0),(.7*cos(i*pi/3),0,.7*sin(i*pi/3)),.05,ROTL,8) for i in range(6)]; fertig('SM_G_Rad',m)
m=M() # Hantelbank
m.box((0,0,.05),(3.2,3.0,.1),hx('4E5A66'),.02); m.box((-.1,0,.52),(1.7,.5,.14),ROTL,.06)
for x in(-.75,.5): m.stab((x,-.2,.1),(x,-.2,.48),.045,EISEN); m.stab((x,.2,.1),(x,.2,.48),.045,EISEN)
for s in(-1,1): m.stab((-.75,s*.62,.1),(-.75,s*.62,1.18),.05,LACK); m.box((-.7,s*.62,1.2),(.16,.08,.1),LACK,.02)
for i,g in enumerate((.17,.21,.25)):
    for s in(-1,1): m.zyl((1.2,-.8+i*.7+s*.16,.1+g),g,.12,GUMMI,'Y',seg=16)
    m.stab((1.2,-1+i*.7,.1+g),(1.2,-.6+i*.7,.1+g),.035,STAHL)
fertig('SM_G_HantelBank',m)
# Moving barbell: zero origin on shaft centre, so it can be lifted as a real separate model.
m=M(); m.stab((0,-1.15,0),(0,1.15,0),.035,STAHL)
for s in(-1,1): m.zyl((0,s*.92,0),.38,.12,GUMMI,'Y'); m.zyl((0,s*1.04,0),.28,.1,ROTL,'Y')
fertig('SM_G_HantelStange',m)
m=M() # Laufband
m.box((0,0,.05),(3.2,2.4,.1),hx('4E5A66'),.02); m.box((-.1,0,.26),(2.1,.9,.16),EISEN,.04); m.box((-.1,0,.35),(2.0,.66,.03),GUMMI,0); [m.box((-.1,s*.42,.37),(2.1,.13,.06),LACK2,.02) for s in(-1,1)]
for s in(-1,1): m.stab((-.95,s*.44,.3),(-1.15,s*.44,1.35),.05,LACK2); m.stab((-1.1,s*.44,1.12),(-.35,s*.44,1.0),.04,LACK)
m.box((-1.15,0,1.4),(.12,1.0,.42),LACK2,.05,(0,.3,0)); m.box((-1.08,0,1.42),(.03,.7,.26),hx('7CE0D8'),0,(0,.3,0),1); fertig('SM_G_Lauf',m)
# ---- Turmdrehkran: Mastschuss 6 m, Kopf mit Drehpunkt unten, Ausleger 78 m auf +X
def fach(m,a,b,n,h,br,col,r,oben=True): # Dreigurtausleger entlang X
    for s in(-1,1): m.stab((a,s*br,0),(b,s*br,0),r,col,8)
    m.stab((a,0,h),(b,0,h),r*1.1,col,8); d=(b-a)/n
    for i in range(n):
        x=a+i*d
        for s in(-1,1): m.stab((x,s*br,0),(x+d/2,0,h),r*.55,col,6); m.stab((x+d/2,0,h),(x+d,s*br,0),r*.55,col,6)
        m.stab((x,-br,0),(x,br,0),r*.55,col,6)
m=M()
for x in(-1.1,1.1):
    for y in(-1.1,1.1): m.stab((x,y,0),(x,y,6),.16,LACK,8)
for k in range(2):
    for z in(k*3,k*3+3):
        pass
    z=k*3
    for i in range(4):
        P=[(-1.1,-1.1),(1.1,-1.1),(1.1,1.1),(-1.1,1.1)]; a=P[i]; b=P[(i+1)%4]; m.stab((*a,z),(*b,z),.09,LACK,6); m.stab((*(a if (i+k)%2 else b),z),(*(b if (i+k)%2 else a),z+3),.08,LACK,6)
# Fixed rack-and-pinion construction lift guide: outer rail face X=1.30,
# matching the cage wheels at X=1.39 with 0.09 m radius. Six-metre sections join seamlessly.
for y in(-.45,.45):
    m.box((1.25,y,3),(.10,.12,6),EISEN,.01)
for z in(.12,2,4,5.88): m.box((1.12,0,z),(.14,2.18,.12),LACK2,.02)
m.box((1.23,0,3),(.10,.15,6),EISEN,.01)
for i in range(30): m.box((1.30,0,.1+i*.2),(.06,.15,.075),STAHL,.008)
fertig('SM_G_KranMast',m)
m=M(); m.zyl((0,0,.4),1.25,.8,EISEN,seg=28); m.box((0,0,2.2),(2.6,2.6,2.8),LACK,.1)
m.T=Matrix.Translation((0,0,3.6)); fach(m,1.2,92,30,2.0,.95,LACK,.13); fach(m,-24,-1.2,8,1.6,.95,LACK,.13); m.T=Matrix()
for s in(-1,1): m.stab((-.9,s*.9,3.6),(0,0,13),.16,LACK,8); m.stab((.9,s*.9,3.6),(0,0,13),.16,LACK,8)
m.stab((0,0,13),(48,0,5.7),.08,EISEN,6); m.stab((0,0,13),(24,0,5.7),.08,EISEN,6); m.stab((0,0,13),(-21,0,5.3),.09,EISEN,6)
for i in range(3): m.box((-22+i*1.7,0,2.6),(1.4,2.2,3.4),hx('A9ABA8'),.06)
m.box((-14,0,4.5),(3,1.8,1.6),LACK2,.1); m.ball((92,0,4.2),.25,ROTL,mat=1,sub=2); m.ball((0,0,13.2),.25,ROTL,mat=1,sub=2);
# Actual end stop: carriage centre 90 m + body half-length 1.2 m < stop at 91.7 m.
for s in(-1,1):
    m.box((91.72,s*.95,3.55),(.24,.38,.48),ROTL,.04); m.box((91.54,s*.95,3.52),(.12,.28,.24),GUMMI,.02)
m.stab((91.86,-.95,3.62),(91.86,.95,3.62),.09,EISEN,8); fertig('SM_G_KranKopf',m)
m=M(); m.box((0,0,-.25),(2.4,2.3,.35),LACK2,.06); [m.zyl((x,s*.95,-.02),.2,.18,EISEN,'Y',seg=14) for x in(-.8,.8) for s in(-1,1)]; fertig('SM_G_Katze',m)
m=M(); m.box((0,0,.9),(1.1,.6,1.1),LACK,.1); m.zyl((0,.34,1.0),.38,.1,EISEN,'Y',seg=18); m.zyl((0,-.34,1.0),.38,.1,EISEN,'Y',seg=18); m.stab((0,0,.4),(0,0,.1),.1,EISEN); m.ring((0,0,-.12),.24,.08,EISEN,'Y',seg=18); fertig('SM_G_Haken',m)
m=M() # Zulage: Bauplatz fuer Grossteile, 18 x 18 m
for x in(-9,9): m.box((x,0,.12),(.5,18.4,.24),LACK,.03)
for y in(-9,9): m.box((0,y,.12),(18.4,.5,.24),LACK,.03)
for i in range(5): m.box((-7+i*3.5,0,.1),(.5,17.4,.2),HOLZ,.02)
for x in(-9,9):
    for y in(-9,9): m.stab((x,y,0),(x,y,2.2),.08,EISEN); m.box((x,y,2.3),(.36,.36,.3),EISEN,.04); m.ball((x,y,2.55),.14,LICHT,mat=1,sub=2)
fertig('SM_G_Zulage',m)
i=q.index('# ---------------------------------------------------------------- Ausgabe'); j=q.index("print('FARBE'"); exec(q[i:j]); print('GERAETE',{o.name:sum(len(p.vertices)-2 for p in o.data.polygons) for o in L})
k=q.index('# Uebersicht'); e=q.index("blatt('blatt_maschinen.png'"); exec(q[k:e]); s.show_shadows=False; sc.view_settings.exposure=1; N={o.name:o for o in L}
blatt('blatt_geraete.png',[N['SM_G_'+x] for x in('Band','Motor','Weiche','Karren','Schleuder','Rohr','Nest','Strom','Rad','HantelBank','Lauf','Haken')],4,4.6)
sc.render.film_transparent=True; sc.render.resolution_x=sc.render.resolution_y=160; sc.view_settings.view_transform='Standard'
for o in sc.objects:
    if o.type=='MESH': o.hide_render=True; o.location=(0,0,0); o.rotation_euler=(0,0,0)
def cp(n,p,r=(0,0,0),f=1): o=bpy.data.objects.new('k',N['SM_G_'+n].data); sc.collection.objects.link(o); o.location=p; o.rotation_euler=r; o.scale=(f,f,f); return o
Bi=[[('Band',(i-1,0,0)) for i in range(3)]+[('Motor',(-1.6,0,0))],[('Karren',(0,0,0))],[('Band',(0,0,0)),('Weiche',(0,0,0))],[('KranMast',(0,0,z)) for z in(0,6,12)]+[('KranKopf',(0,0,18),(0,0,0),.33)],[('Schleuder',(0,0,0)),('Rohr',(0,0,1.5),(0,-.7,0))],[('Nest',(0,0,0))],[('Strom',(0,0,0)),('Rad',(1.2,-.75,1.1))]]
for n,T in enumerate(Bi):
    K=[cp(*t) for t in T]; bpy.context.view_layer.update(); P=[o.matrix_world@Vector(c) for o in K for c in o.bound_box]; mi=(Vector([min(p[i] for p in P) for i in range(3)])+Vector([max(p[i] for p in P) for i in range(3)]))/2; g=.92*max((a-mi).length for a in P)*2
    d=Vector((.8,-1,.55)).normalized(); cam.location=mi+d*60; cam.data.clip_end=300; cam.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler(); cam.data.ortho_scale=g; sc.render.filepath=f'D:/BuildTheEiffel/Modelle/bilder/B_G{n}.png'; bpy.ops.render.render(write_still=True)
    for o in K: bpy.data.objects.remove(o)
print('FERTIG')
