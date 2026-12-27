# Rohstoffe und Handarbeit: Adern, Bohrer, Feldschmiede, Werkbank, Erz, Kohle. Meter
q=open('D:/BuildTheEiffel/Modelle/modelle.py',encoding='utf8').read(); exec(q[:q.index('# ---------------------------------------------------------------- Block')])
SP=Matrix.Diagonal((1,-1,1,1)); GUMMI,GUMMI2,EISEN,LACK,LACK2,ROTL=[hx(x) for x in '34373B 4A4E54 3A3E44 F0A91E 2E7F86 D8482F'.split()]; LICHT=hx('FFE08A'); GRN=hx('66E07A')
random.seed(4); GLUT=hx('FF8A2A'); ERZ,ERZ2,KOHLE,KOHLE2,FELS,FELS2=[hx(x) for x in 'B4502C 8A3A22 24262B 3A3D45 9C9488 7F786E'.split()]
def brocken(m,c,r,col,mat=0,flach=.8):
    s=random.random()*99; m.ball(c,r,col,(1,random.uniform(.75,1),flach),2,mat,(random.random()*3,random.random()*3,random.random()*3),lambda v:1+.28*noise.noise(v*1.7+Vector((s,s,s))))
def ader(n,a,b):
    m=M()
    for i in range(11): w=i*2*pi/11; brocken(m,(cos(w)*2.3,sin(w)*2.3,.12),random.uniform(.55,.95),FELS if i%2 else FELS2)
    for i in range(16): w=random.random()*6.3; d=random.uniform(.2,1.7); brocken(m,(cos(w)*d,sin(w)*d,.15+(1.7-d)*.35),random.uniform(.35,.62),a if i%3 else b)
    fertig(n,m)
ader('SM_G_AderErz',ERZ,ERZ2); ader('SM_G_AderKohle',KOHLE,KOHLE2)
m=M(); [brocken(m,(random.uniform(-.25,.25),random.uniform(-.2,.2),random.uniform(-.1,.15)),random.uniform(.2,.3),ERZ if i%2 else ERZ2) for i in range(6)]; fertig('SM_G_Erz',m)
m=M(); [brocken(m,(random.uniform(-.25,.25),random.uniform(-.2,.2),random.uniform(-.1,.15)),random.uniform(.2,.3),KOHLE if i%2 else KOHLE2) for i in range(6)]; fertig('SM_G_Kohle',m)
m=M() # Bohrer: Bohrturm ueber der Ader, 5,6 m breit; der Kopf haengt bei z 2.6
for x in(-2.4,2.4):
    for y in(-2.4,2.4): m.stab((x,y,0),(x*.35,y*.35,5.4),.13,LACK); m.box((x,y,.1),(.8,.8,.2),EISEN,.04)
for z,f in((1.6,.807),(3.4,.59)):
    k=2.4*f
    for s in(-1,1): m.stab((-k,s*k,z),(k,s*k,z),.07,LACK); m.stab((s*k,-k,z),(s*k,k,z),.07,LACK)
m.box((0,0,5.5),(2.1,2.1,.3),LACK2,.05); m.box((0,0,6.1),(1.3,1.1,.9),LACK2,.1); m.zyl((0,.75,6.1),.35,.3,ROTL,'Y',seg=22); m.ball((0,0,6.7),.13,LICHT,mat=1,sub=2)
m.box((-2.1,0,1.0),(1.0,1.5,.9),LACK,.08,(0,-.5,0)); m.box((-2.55,0,.6),(.7,1.1,.12),EISEN,.02,(0,-.4,0)); fertig('SM_G_Bohrer',m)
m=M(); m.zyl((0,0,1.4),.13,2.8,STAHL,seg=14); m.zyl((0,0,-.25),.55,.9,EISEN,r2=.12,seg=20) if False else m.zyl((0,0,-.3),.08,1.0,EISEN,r2=.55,seg=20)
for i in range(8): w=i*1.1; m.box((cos(w)*(.16+.045*i),sin(w)*(.16+.045*i),-.72+i*.11),(.3,.12,.08),STAHL,.01,(0,0,w))
m.zyl((0,0,.3),.62,.2,ROTL,seg=22); fertig('SM_G_Bohrkopf',m)
m=M() # Feldschmiede
m.box((0,0,.45),(2.6,2.0,.9),hx('A8492F'),.06); [m.box((-1.0+i*.5+(j%2)*.2,-1.01,.18+j*.26),(.42,.04,.2),hx('BC5C3E'),.01) for i in range(5) for j in range(3)]
m.box((.2,0,.95),(1.7,1.4,.14),EISEN,.03); [brocken(m,(.2+random.uniform(-.6,.6),random.uniform(-.5,.5),1.02),.18,GLUT if 'GLUT' in globals() and i%2 else KOHLE,1 if 'GLUT' in globals() and i%2 else 0) for i in range(14)]
for x in(-.85,.95):
    for y in(-.75,.75): m.stab((x,y,.9),(x,y,2.1),.05,EISEN)
b=bmesh.new(); bmesh.ops.create_cone(b,cap_ends=True,segments=4,radius1=1.55,radius2=.36,depth=.9); m.add(b,EISEN,0,Matrix.Translation((.05,0,2.5))@Matrix.Rotation(pi/4,4,'Z')); m.zyl((.05,0,3.6),.26,1.5,EISEN,seg=16); m.zyl((.05,0,4.4),.38,.14,EISEN,seg=16)
m.box((-1.75,0,.6),(.7,.9,.5),HOLZ,.1,(0,.25,0)); m.stab((-1.4,0,.75),(-.6,0,.95),.08,EISEN); fertig('SM_G_Schmiede',m)
m=M() # Werkbank mit Amboss
m.box((0,0,.88),(2.7,1.2,.14),HOLZ,.03); [m.box((x,y,.42),(.16,.16,.84),HOLZ,.02) for x in(-1.2,1.2) for y in(-.45,.45)]; m.box((0,0,.3),(2.4,.9,.07),HOLZ,.01)
m.box((-.85,0,1.02),(.35,.3,.16),EISEN,.03); m.box((-.85,0,1.2),(.62,.26,.2),STAHL,.04); m.zyl((-.42,0,1.22),.11,.36,STAHL,'X',r2=.03,seg=14)
m.box((.35,.3,1.02),(.7,.4,.05),hx('7F8894'),.01); [m.zyl((.75+i*.13,-.3,1.0),.04,.12,hx('A9B1BA'),seg=10,bev=0) for i in range(4)]; m.box((.3,-.2,1.03),(.8,.13,.13),hx('A07A58'),.01); m.box((1.15,.2,1.05),(.2,.24,.22),ROTL,.03)
m.box((0,.62,1.6),(2.7,.08,1.2),HOLZ,.02); [m.stab((-.9+i*.45,.55,1.45),(-.9+i*.45,.55,1.95),.03,HOLZ) for i in range(5)]; [m.box((-.9+i*.45,.55,1.97),(.2,.1,.12),EISEN,.02) for i in range(5)]; fertig('SM_G_Werkbank',m)
m=M(); m.box((0,0,.3),(2.2,.9,.14),LACK2,.04); m.dreh([(0,0),(.9,0),(0,1.2)],LACK2,4) if False else None; m.zyl((1.3,0,.3),.9,.14,LACK2,'Z',seg=3); m.zyl((-1.3,0,.3),.9,.14,LACK2,'Z',seg=3,rot=(0,0,pi)); fertig('SM_G_Pfeil',m)
m=M(); m.zyl((0,0,.3),1.1,.2,ROTL,seg=30); m.box((0,0,.45),(1.6,.3,.16),WEISS,.03,(0,0,pi/4)); m.box((0,0,.45),(1.6,.3,.16),WEISS,.03,(0,0,-pi/4)); fertig('SM_G_Kreuz',m)
i=q.index('# ---------------------------------------------------------------- Ausgabe'); j=q.index("print('FARBE'"); exec(q[i:j]); print('GERAETE',{o.name:sum(len(p.vertices)-2 for p in o.data.polygons) for o in L})
k=q.index('# Uebersicht'); e=q.index("blatt('blatt_maschinen.png'"); exec(q[k:e]); s.show_shadows=False; sc.view_settings.exposure=1; N={o.name:o for o in L}
blatt('blatt_fabrik.png',[N['SM_G_'+x] for x in('AderErz','AderKohle','Bohrer','Bohrkopf','Schmiede','Werkbank','Erz','Kohle')],4,6)
sc.render.film_transparent=True; sc.render.resolution_x=sc.render.resolution_y=160; sc.view_settings.view_transform='Standard'
for o in sc.objects:
    if o.type=='MESH': o.hide_render=True; o.location=(0,0,0); o.rotation_euler=(0,0,0)
def cp(n,p,r=(0,0,0),f=1): o=bpy.data.objects.new('k',N['SM_G_'+n].data); sc.collection.objects.link(o); o.location=p; o.rotation_euler=r; o.scale=(f,f,f); return o
Bi=[[('AderErz',(0,0,0)),('Bohrer',(0,0,0)),('Bohrkopf',(0,0,2.4))],[('AderKohle',(0,0,0)),('Bohrer',(0,0,0)),('Bohrkopf',(0,0,2.4))],[('Pfeil',(0,0,0))],[('Kreuz',(0,0,0))],[('Erz',(0,0,0))],[('Kohle',(0,0,0))]]
for n,T in enumerate(Bi):
    K=[cp(*t) for t in T]; bpy.context.view_layer.update(); P=[o.matrix_world@Vector(c) for o in K for c in o.bound_box]; mi=(Vector([min(p[i] for p in P) for i in range(3)])+Vector([max(p[i] for p in P) for i in range(3)]))/2; g=.92*max((a-mi).length for a in P)*2
    d=Vector((.8,-1,.55)).normalized(); cam.location=mi+d*60; cam.data.clip_end=300; cam.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler(); cam.data.ortho_scale=g; sc.render.filepath='D:/BuildTheEiffel/Modelle/bilder/'+['B_B0','B_B1','B_B2','B_B3','B_I4','B_I5'][n]+'.png'; bpy.ops.render.render(write_still=True)
    for o in K: bpy.data.objects.remove(o)
print('FERTIG')
