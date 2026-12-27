# Paris rund um den Eiffelturm, selbst nachgebaut. blender -b -P paris.py   Meter; X = Suedost (Marsfeld), Y = Suedwest, Turm im Ursprung
q=open('D:/BuildTheEiffel/Modelle/modelle.py',encoding='utf8').read(); exec(q[:q.index('# ---------------------------------------------------------------- Block')])
SP=Matrix.Diagonal((1,-1,1,1)) # Unreal spiegelt Y beim Einlesen
STEIN,STEIN2,SCHIEFER,ZINK,GLAS,EISEN,RASEN,RASEN2,KIES,ASPH,PFLASTER,WASSER=[hx(x) for x in 'E6D8BC D3C2A0 5B6672 8C98A3 3A4650 2C2F33 74A84C 5F9440 D9C8A0 6E7074 C9BFAE 3E8794'.split()]
def b0(m,c,g,col,mat=0,rot=(0,0,0)): m.box(c,g,col,0,rot,mat)
# ---- Wohnhaeuser im Stil Haussmanns: Fassade auf +X und -X, 16 m breit, 14 m tief
def haus(n,st,etagen,laden,rund):
    r=random.Random(n); m=M(); h0=4.6; he=3.2; H=h0+he*etagen; b0(m,(0,0,H/2),(13,16,H),st)
    st2=misch(st,STEIN2,.6)
    for z in(h0,H): b0(m,(0,0,z),(14,16,.5),st2)
    for s in(1,-1):
        x=s*6.5
        for i in range(5):
            y=-6.4+i*3.2
            for e in range(etagen):
                z=h0+he*e+.45; b0(m,(x,y,z+1.15),(.16,1.25,2.3),GLAS); b0(m,(x+s*.05,y,z+2.42),(.3,1.7,.22),st2)
                if e not in(1,etagen-1): b0(m,(x+s*.22,y,z+.35),(.3,1.5,.7),EISEN)
            b0(m,(x,y,1.75),(.2,2.5,3.1),laden if s>0 else GLAS); b0(m,(x+s*.06,y,1.5),(.2,2,2.2),GLAS)
        for e in(1,etagen-1): b0(m,(x+s*.55,0,h0+he*e+.1),(1.2,15.6,.2),st2); b0(m,(x+s*1.1,0,h0+he*e+.65),(.08,15.6,.9),EISEN)
        if laden!=GLAS and s>0 and n%2==0:
            for i in range(5): b0(m,(x+.8,-6.4+i*3.2,3.35),(1.6,2.8,.1),(ROT,WEISS)[i%2] if n==0 else (hx('2E6B57'),CREME)[i%2],0,(0,.35,0))
    # Mansarddach
    b=bmesh.new(); P=[(6.6,H+.2),(5.1,H+4.2),(2.2,H+5.4),(-2.2,H+5.4),(-5.1,H+4.2),(-6.6,H+.2)]; v=[[b.verts.new((x,y,z)) for x,z in P] for y in(-8,8)]
    for i in range(5): b.faces.new((v[0][i],v[0][i+1],v[1][i+1],v[1][i]))
    b.faces.new(v[1]); b.faces.new(v[0][::-1]); bmesh.ops.recalc_face_normals(b,faces=b.faces[:]); m.add(b,SCHIEFER if n!=2 else ZINK)
    for s in(1,-1):
        for i in range(4): y=-4.8+i*3.2; b0(m,(s*5.7,y,H+1.9),(1.5,1.5,2.3),st2); b0(m,(s*6.47,y,H+1.9),(.1,1,1.6),GLAS); b0(m,(s*5.7,y,H+3.1),(1.8,1.8,.18),ZINK)
    for y in(-7.4,7.4):
        b0(m,(0,y,H+5.6),(5,.9,2.6),hx('C98F6B'))
        for i in range(5): m.zyl((-2+i,y,H+7.3),.18,.8,hx('B9603C'),seg=6,bev=0)
    fertig(f'SM_P_Haus{n}',m)
# ---- Baeume, Laternen, Baenke
def laub(m,c,k,g,sk=(1,1,.95),sub=2,sd=0):
    m.ball(c,k,lambda p:misch(misch(g,DUNKEL,.35),misch(g,hx('E8F0A0'),.18),.5+p.z*.6),sk,sub,form=lambda p:1+.16*noise.noise(p*2.4+Vector((sd,0,0)))); KR.append((Vector(c),k,g,sk,sd))
KR=[]
# Einzelne Blaetter auf den Kronen: eigenes Netz, das nur in der Naehe gezeichnet wird
def blaetter(n,dichte,gr,kasten=None):
    m=M(); b=bmesh.new(); la=b.loops.layers.color.new('Col'); r=random.Random(5)
    def blatt(p,nn,g,h):
        t=nn.cross(Vector((r.uniform(-1,1),r.uniform(-1,1),r.uniform(-1,1)))).normalized(); q=(nn*r.uniform(.25,1.0)+t).normalized(); w=q.cross(nn).normalized() if r.random()<.5 else nn.cross(q).normalized(); l=gr*r.uniform(.7,1.35); br=l*.42
        f=b.faces.new([b.verts.new(p+x) for x in(-nn*.04,q*l*.5+w*br*.5,q*l+nn*.03,q*l*.5-w*br*.5)]); fa=misch(misch(g,DUNKEL,.17),misch(g,hx('E8F0A0'),.30),max(0,min(1,.5+h*.45+r.uniform(-.28,.28))))
        for lo in f.loops: lo[la]=(*fa[:3],1)
    for i,(c,k,g,sk,sd) in enumerate(KR):
        for _ in range(int(dichte*k*k*(sk[2]+1)*.5)):
            d=Vector((r.gauss(0,1),r.gauss(0,1),r.gauss(0,1))).normalized(); f=1+.16*noise.noise(d*2.4+Vector((sd,0,0))); p=c+Vector((d.x*sk[0],d.y*sk[1],d.z*sk[2]))*k*f*.97
            if any(j!=i and (Vector(((p.x-c2.x)/s2[0],(p.y-c2.y)/s2[1],(p.z-c2.z)/s2[2])).length<k2*.93) for j,(c2,k2,_,s2,_) in enumerate(KR)): continue
            blatt(p,Vector((d.x/sk[0],d.y/sk[1],d.z/sk[2])).normalized(),g,d.z)
    if kasten:
        c,g3,g=kasten
        for _ in range(int(dichte*9)):
            ax=r.choice((0,0,1,1,2)); si=r.choice((-1,1)); p=[r.uniform(-.5,.5) for _ in range(3)]; p[ax]=si*.5; nn=Vector((0,0,0)); nn[ax]=si; blatt(Vector([c[i]+p[i]*g3[i]*(.97 if i==ax else .94) for i in range(3)]),nn,g,p[2]*2)
    me=bpy.data.meshes.new(n); b.to_mesh(me); b.free(); me.color_attributes.active_color_index=0; me.color_attributes.render_color_index=0; me.materials.append(MS[0]); o=bpy.data.objects.new(n,me); bpy.context.scene.collection.objects.link(o); L.append(o); KR.clear()
LAUB=[]
def stamm(m,r,h,col,r2): m.zyl((0,0,h/2-.35),r,h+.7,col,r2=r2,seg=10,bev=0); m.zyl((0,0,.0),r*1.9,.8,col,r2=r*1.02,seg=10,bev=0)
for n in(0,1):
    m=M(); stamm(m,.28,4,hx('6B5440'),.18); g=(hx('5C9A3E'),hx('78AE45'))[n]
    for i,(x,y,z,k) in enumerate(((0,0,6.6,2.7),(1.3,.7,5.4,1.8),(-1.2,.9,5.7,1.9),(.2,-1.4,5.5,1.9),(.1,.2,8.7,1.8))): laub(m,(x,y,z),k,g,sd=n*9+i)
    fertig(f'SM_P_Baum{n}',m); blaetter(f'SM_P_Laub{n}',60,.46)
# Platane hoch, Pappel schmal, Kastenlinde geschnitten wie am Marsfeld, Kirsche rosa
m=M(); stamm(m,.32,6,hx('B8AE98'),.2)
for i,(x,y,z,k) in enumerate(((0,0,9.5,3.2),(1.8,.6,7.6,2.2),(-1.7,.9,8.2,2.3),(.3,-1.9,7.8,2.2),(.2,.4,12.2,2.2),(-.9,-.9,11,2))): laub(m,(x,y,z),k,hx('86A84A'),sd=i)
fertig('SM_P_Baum2',m); blaetter('SM_P_Laub2',46,.52)
m=M(); stamm(m,.22,2,hx('6B5440'),.2); laub(m,(0,0,6.2),1.5,hx('4E8A45'),(1,1,3.4),3); fertig('SM_P_Baum3',m); blaetter('SM_P_Laub3',170,.36)
m=M(); stamm(m,.2,3.4,hx('6B5440'),.18); m.box((0,0,5.2),(4.6,4.6,3.8),lambda p:misch(hx('4F8A3A'),hx('8BBB55'),.5+p.z*.22),.7); fertig('SM_P_Baum4',m); blaetter('SM_P_Laub4',150,.38,((0,0,5.2),(4.6,4.6,3.8),hx('6FA548')))
m=M(); m.stab((-.02,0,-.6),(.2,.1,2.6),.17,hx('5A3F36'),8); m.zyl((0,0,0),.33,.8,hx('5A3F36'),r2=.17,seg=10,bev=0)
for i,(x,y,z,k) in enumerate(((0,0,3.9,1.7),(1.1,.5,3.3,1.2),(-1.0,.6,3.4,1.2),(.2,-1.1,3.3,1.2))): laub(m,(x,y,z),k,hx('F0A5BE'),sd=i)
fertig('SM_P_Baum5',m); blaetter('SM_P_Laub5',150,.27)
m=M()
for i,(x,y,z,k) in enumerate(((0,0,.45,.65),(.5,.2,.35,.45),(-.45,.25,.35,.48),(.05,-.45,.32,.45))): laub(m,(x,y,z),k,hx('5E9A40'),sd=i)
fertig('SM_P_Busch',m); blaetter('SM_P_Laub6',420,.17)
m=M(); r_=random.Random(3)
for i in range(7):
    a=i*2.4; x,y=.16*math.sqrt(i)*cos(a),.16*math.sqrt(i)*sin(a); h=.26+r_.random()*.14; m.stab((x,y,0),(x,y,h),.012,hx('4F8A3A'),4); m.ball((x,y,h+.03),.062,WEISS,(1,1,.6),1); m.ball((x,y,h+.06),.026,hx('F6C12D'),sub=1)
fertig('SM_P_Blume',m)
m=M(); b=bmesh.new()
for i in range(20): # gebogene Halme aus zwei Stuecken
    a=i*2.4; x,y=.075*math.sqrt(i)*cos(a),.075*math.sqrt(i)*sin(a); h=.16+r_.random()*.22; w_=.016+r_.random()*.008; bg=.05+.09*r_.random(); a2=a+r_.uniform(-.8,.8); d=(cos(a2)*bg,sin(a2)*bg); qq=(-sin(a2)*w_,cos(a2)*w_); mi=(x+d[0]*.35,y+d[1]*.35,h*.6)
    for s_ in(1,-1):
        A_=[b.verts.new(p) for p in((x-qq[0],y-qq[1],-.03),(x+qq[0],y+qq[1],-.03),(mi[0]+qq[0]*.75,mi[1]+qq[1]*.75,mi[2]),(mi[0]-qq[0]*.75,mi[1]-qq[1]*.75,mi[2]),(x+d[0],y+d[1],h))]; b.faces.new([A_[0],A_[1],A_[2],A_[3]][::s_]); b.faces.new([A_[3],A_[2],A_[4]][::s_])
m.add(b,lambda p:misch(hx('4F8A34'),hx('A5CC5E'),p.z*3)); fertig('SM_P_Gras',m)
m=M(); m.ball((0,0,.08),.17,hx('8A7A62'),(1.35,.85,.62),2); m.ball((-.2,0,.15),.06,hx('5F5442'),(1.5,.7,.6),1); m.stab((.14,0,.12),(.19,0,.27),.035,hx('2E7A52'),8); m.ball((.2,0,.30),.062,hx('2E7A52'),sub=2); m.ball((.275,0,.285),.03,hx('F0A33A'),(1.5,.9,.4),1); m.ring((.165,0,.19),.034,.009,WEISS,seg=12); fertig('SM_P_Ente',m)
m=M(); m.ball((0,0,.28),.5,lambda p:misch(hx('8F8B82'),hx('B5AF9F'),.5+noise.noise(p*3)),(1.2,.9,.7),2,form=lambda p:1+.3*noise.noise(p*1.7)); fertig('SM_P_Stein',m)
m=M(); m.zyl((0,0,.3),.22,.6,EISEN,seg=8,bev=0); m.zyl((0,0,2.2),.07,3.4,EISEN,seg=8,bev=0); m.zyl((0,0,4.15),.17,.6,hx('FFE9B0'),r2=.26,seg=6,bev=0,mat=1); m.zyl((0,0,4.55),.3,.22,EISEN,r2=.05,seg=6,bev=0); fertig('SM_P_Laterne',m)
m=M()
for i in range(3): b0(m,(-.18+i*.18,0,.46),(.14,1.9,.05),hx('4E7A4A'))
for i in range(2): b0(m,(-.32,0,.68+i*.18),(.05,1.9,.13),hx('4E7A4A'))
for y in(-.8,.8): b0(m,(-.05,y,.23),(.5,.07,.46),EISEN); b0(m,(-.33,y,.65),(.05,.07,.5),EISEN)
fertig('SM_P_Bank',m)
# ---- Pont d'Iena, 155 m, laeuft entlang X; Fahrbahn auf Hoehe 0.3
m=M(); b0(m,(0,0,.1),(160,34,.5),PFLASTER); b0(m,(0,0,.37),(160,20,.06),ASPH)
for i in range(16): b0(m,(-75+i*10,0,.41),(4,.25,.03),WEISS)
for s in(1,-1):
    b0(m,(0,s*16.6,.95),(160,.7,1.3),STEIN); b0(m,(0,s*16.6,1.65),(160,1,.2),STEIN2)
    for x in(-78,78): b0(m,(x,s*19,2.4),(4,4,4.8),STEIN); b0(m,(x,s*19,5),(4.6,4.6,.5),STEIN2); m.ball((x,s*19,6.6),1.2,hx('9A917F'),(1.5,.7,1.1),2); m.zyl((x+.9,s*19,7.7),.4,1.5,hx('9A917F'),seg=8,bev=0)
fertig('SM_P_Bruecke',m)
# ---- Palais de Chaillot: zwei geschwungene Fluegel, offen zum Turm (+X)
m=M(); b0(m,(4,0,2),(40,56,4),PFLASTER)
for k in range(6): b0(m,(26+k*1.5,0,1.75-k*.3),(1.5,50,3.5-k*.6),STEIN)
for s in(1,-1):
    b0(m,(-4,s*39,15),(34,24,30),STEIN); b0(m,(-4,s*39,30.6),(36,26,1.2),STEIN2)
    for i in range(5): b0(m,(13.1,s*(30.5+i*4.2),15),(.4,1.8,20),GLAS)
    n=14
    for i in range(n):
        a=(i+.5)/n*1.25; R=112; x=-4+R*(1-cos(a))*1.05; y=s*(51+R*sin(a)*.98); w=a*s; b0(m,(x,y,10),(17,10.6,20),STEIN,0,(0,0,w)); b0(m,(x,y,20.4),(18.5,10.9,.9),STEIN2,0,(0,0,w))
        for j in(-1,1): e=Vector((8.6,j*2.6)); b0(m,(x+e.x*cos(w)-e.y*sin(w),y+e.x*sin(w)+e.y*cos(w),10),(.4,2,14),GLAS,0,(0,0,w))
    b0(m,(-4+R*(1-cos(1.3))*1.05,s*(51+R*sin(1.33)*.98),12),(26,26,24),STEIN)
fertig('SM_P_Chaillot',m)
def kuppel(m,c,r,h,col,gold=None):
    x,y,z=c; m.dreh([(r,0),(r,h*.35),(r*.96,h*.36),(r*.93,h*.5),(r*.8,h*.7),(r*.52,h*.88),(r*.2,h*.97),(.01,h)],col,24,c=c)
# ---- Ecole Militaire, Front zeigt nach -X
m=M(); b0(m,(12,0,8),(24,190,16),STEIN); b0(m,(12,0,18),(20,186,4),SCHIEFER); b0(m,(8,0,11),(30,40,22),STEIN)
for i in range(38):
    y=-92.5+i*5
    if abs(y)>21:
        for z in(4.2,11): b0(m,(-.05,y,z),(.3,2,4),GLAS)
for i in range(8): m.zyl((-9,-16+i*4.6,10),.9,17,STEIN2,seg=10,bev=0)
b0(m,(-8,0,19.6),(5,40,2.6),STEIN2); b0(m,(8,0,25),(24,30,6),SCHIEFER); m.dreh([(14,28),(13,33),(9,39),(4,42),(3,46),(.05,50)],SCHIEFER,4)
for s in(1,-1): b0(m,(12,s*90,12),(30,26,24),STEIN); b0(m,(12,s*90,26),(24,20,4),SCHIEFER)
fertig('SM_P_Militaer',m)
# ---- Fernziele
m=M(); b0(m,(0,0,22),(50,50,44),STEIN); m.zyl((0,0,53),16,20,STEIN,seg=24)
for i in range(16): a=i*pi/8; m.zyl((17*cos(a),17*sin(a),53),1.1,18,STEIN2,seg=8,bev=0)
kuppel(m,(0,0,63),16.5,26,hx('D9A62B')); m.zyl((0,0,94),3.4,11,hx('E7BE4A'),seg=10); m.zyl((0,0,103),1.4,10,hx('E7BE4A'),r2=.05,seg=8,bev=0); fertig('SM_P_Invalides',m)
m=M()
for s in(1,-1): b0(m,(0,s*15,14.5),(22,15,29),STEIN); b0(m,(11.2,s*15,9),(.8,8,12),STEIN2); b0(m,(-11.2,s*15,9),(.8,8,12),STEIN2)
b0(m,(0,0,39),(22,45,20),STEIN); b0(m,(0,0,36),(24,47,1.6),STEIN2); b0(m,(0,0,48),(23.5,46.5,2),STEIN2)
b=bmesh.new(); bmesh.ops.create_cone(b,cap_ends=True,segments=32,radius1=7.4,radius2=7.4,depth=22.3); b.transform(Matrix.Translation((0,0,22))@Matrix.Rotation(pi/2,4,'Y')); m.add(b,misch(STEIN2,DUNKEL,.45)); fertig('SM_P_Triumph',m)
m=M(); m.dreh([(520,0),(430,18),(300,52),(170,88),(60,100),(.05,101)],lambda p:misch(hx('7FA35C'),hx('C9B99A'),.5+.5*noise.noise(p*.02)),48); W=hx('F6F2E8'); b0(m,(0,0,116),(80,46,32),W)
kuppel(m,(-6,0,140),12,44,W)
for x,y in((-24,16),(-24,-16),(14,16),(14,-16)): m.zyl((x,y,134),6,14,W,seg=16); kuppel(m,(x,y,140),6,22,W)
b0(m,(38,0,140),(12,12,64),W); kuppel(m,(38,0,172),6,16,W); fertig('SM_P_Sacre',m)
m=M(); b0(m,(0,0,105),(34,62,210),hx('3E3A38'))
for z in range(8,206,7): b0(m,(0,0,z),(34.5,62.5,1),hx('5A5552'))
fertig('SM_P_Montparnasse',m)
# ---- Boot, Aufzug, Montageplatz
m=M(); b0(m,(0,0,.6),(46,8,1.8),WEISS); b0(m,(24.5,0,.8),(5.6,5.6,1.4),WEISS,0,(0,0,pi/4)); b0(m,(-2,0,2.6),(36,6.8,2.2),hx('86B7C9')); b0(m,(-2,0,3.8),(37,7.4,.25),WEISS); b0(m,(0,0,-.1),(46.3,8.2,.5),ROT)
for i in range(12): b0(m,(-19+i*3.1,0,2.6),(.2,7,2.3),WEISS)
fertig('SM_P_Boot',m)
m=M(); b0(m,(0,0,.1),(2.6,2.6,.2),GELB); b0(m,(0,0,2.9),(2.7,2.7,.2),GELB)
for x in(-1.2,1.2):
    for y in(-1.2,1.2): b0(m,(x,y,1.5),(.14,.14,2.8),GELB)
for y in(-1.2,1.2): b0(m,(0,y,1),(2.4,.07,.07),GELB); b0(m,(0,y,.55),(2.4,.05,.05),GELB)
b0(m,(-1.2,0,1),(.07,2.4,.07),GELB); fertig('SM_P_Aufzug',m)
m=M(); b0(m,(0,0,.12),(8,9,.24),HOLZ)
for i in range(9): b0(m,(0,-4+i,.25),(8,.06,.03),misch(HOLZ,DUNKEL,.4))
for y in(-4.2,4.2):
    m.stab((-1.6,y,0),(0,y,5.2),.12,GELB); m.stab((1.6,y,0),(0,y,5.2),.12,GELB)
m.stab((0,-4.2,5.2),(0,4.2,5.2),.16,GELB); m.zyl((0,0,4.6),.35,.4,DUNKEL,'Y'); m.stab((0,0,4.5),(0,0,2.8),.03,EISEN); m.ring((0,0,2.65),.16,.05,EISEN,'X',seg=16); fertig('SM_P_Platz',m)
i=q.index('# ---------------------------------------------------------------- Ausgabe'); j=q.index("print('FARBE'"); exec(q[i:j]); print('PARIS',len(L),{o.name:sum(len(p.vertices)-2 for p in o.data.polygons) for o in L})
k=q.index('# Uebersicht'); e=q.index("blatt('blatt_maschinen.png'"); exec(q[k:e])
def einzeln(n,pos,gr,ziel):
    for o in L: o.hide_render=o.name!=n; o.location=(0,0,0); o.rotation_euler=(0,0,0)
    cam.data.ortho_scale=gr; cam.data.clip_end=9000; cam.location=pos; cam.rotation_euler=(Vector(ziel)-Vector(pos)).to_track_quat('-Z','Y').to_euler(); sc.render.resolution_x,sc.render.resolution_y=900,560; sc.render.filepath=f'D:/BuildTheEiffel/Modelle/p_{n}.png'; bpy.ops.render.render(write_still=True)
s.show_shadows=False
einzeln('SM_P_Chaillot',(300,-120,160),340,(20,0,10)); einzeln('SM_P_Militaer',(-300,-150,160),260,(0,0,14)); einzeln('SM_P_Invalides',(300,-200,200),260,(0,0,45)); einzeln('SM_P_Sacre',(900,-500,500),1150,(0,0,80)); einzeln('SM_P_Baum1',(20,-20,16),14,(0,0,5)); einzeln('SM_P_Triumph',(100,-60,70),90,(0,0,24)); einzeln('SM_P_Boot',(60,-50,45),60,(0,0,2))
print('FERTIG')
