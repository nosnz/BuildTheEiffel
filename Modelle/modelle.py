# Klotz - alle Modelle, selbst entworfen. blender -b -P modelle.py   (Meter, +X zeigt zum Wuerfel)
import bpy, bmesh, math, random, sys, os
from mathutils import Matrix, Vector, noise
OUT='D:/BuildTheEiffel/Modelle/fbx/'; os.makedirs(OUT,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
MS=[bpy.data.materials.new(n) for n in('Matt','Leucht')]
pi=math.pi; sin,cos=math.sin,math.cos
def hx(h): return tuple(int(h[i:i+2],16)/255 for i in(0,2,4))+(1,)
ORANGE,GELB,BLAU,ROT,WEISS,GRAU,DUNKEL,HOLZ,GRUEN,HAUT,STAHL,TUERKIS,LILA,CREME=[hx(x) for x in 'F2762E F6C12D 2F6FB5 D94436 F4F1EA 9AA0A6 2B2E34 A9713F 5FA64A F2C39B 737B85 2FA7A0 7A55C7 E9DCC0'.split()]
class M:
    def __init__(s): s.bm=bmesh.new(); s.c=s.bm.loops.layers.color.new('Col'); s.uv=s.bm.loops.layers.uv.new('UV'); s.T=Matrix()
    def add(s,b,col,mat=0,T=None,scharf=38):
        """b = Teil-bmesh; col = Farbe oder Funktion(punkt)->Farbe"""
        T=s.T@(T or Matrix()); b.normal_update()
        me=bpy.data.meshes.new('t')
        for f in b.faces: f.smooth=True; f.material_index=mat
        for e in b.edges: e.smooth=e.is_manifold and e.calc_face_angle(0)<math.radians(scharf)
        cl=b.loops.layers.color.new('Col') if not b.loops.layers.color else b.loops.layers.color[0]
        for f in b.faces:
            for l in f.loops: l[cl]=col(l.vert.co) if callable(col) else col
        b.transform(T)
        if T.determinant()<0: bmesh.ops.reverse_faces(b,faces=b.faces[:])
        b.to_mesh(me); b.free(); n=len(s.bm.faces); s.bm.from_mesh(me); bpy.data.meshes.remove(me)
    def box(s,c,g,col,bev=.03,rot=(0,0,0),mat=0):
        b=bmesh.new(); bmesh.ops.create_cube(b,size=1); b.transform(Matrix.Diagonal((*g,1)))
        w=min(bev,min(g)*.45)
        if w>0: bmesh.ops.bevel(b,geom=b.edges[:],offset=w,segments=2,profile=.6,affect='EDGES')
        s.add(b,col,mat,lage(c,rot))
    def zyl(s,c,r,h,col,ax='Z',r2=None,seg=24,bev=.02,mat=0,rot=(0,0,0)):
        b=bmesh.new(); bmesh.ops.create_cone(b,cap_ends=True,segments=seg,radius1=r,radius2=r if r2 is None else r2,depth=h)
        k=[e for e in b.edges if any(len(f.verts)>4 for f in e.link_faces)]
        if bev and k and (r2 is None or r2>bev*2): bmesh.ops.bevel(b,geom=k,offset=min(bev,h*.3,r*.4),segments=2,profile=.6,affect='EDGES')
        A={'Z':Matrix(),'X':Matrix.Rotation(pi/2,4,'Y'),'Y':Matrix.Rotation(-pi/2,4,'X')}[ax]
        s.add(b,col,mat,lage(c,rot)@A)
    def ball(s,c,r,col,sk=(1,1,1),sub=3,mat=0,rot=(0,0,0),form=None):
        b=bmesh.new(); bmesh.ops.create_icosphere(b,subdivisions=sub,radius=1)
        if form:
            for v in b.verts: v.co*=form(v.co)
        s.add(b,col,mat,lage(c,rot)@Matrix.Diagonal((r*sk[0],r*sk[1],r*sk[2],1)),60)
    def stab(s,a,b,r,col,seg=10,mat=0):
        a,b=Vector(a),Vector(b); d=b-a; q=bmesh.new(); bmesh.ops.create_cone(q,cap_ends=True,segments=seg,radius1=r,radius2=r,depth=d.length)
        s.add(q,col,mat,Matrix.Translation((a+b)/2)@d.to_track_quat('Z','Y').to_matrix().to_4x4())
    def ring(s,c,R,r,col,ax='Z',mat=0,flach=1,seg=48,rot=(0,0,0)):
        b=bmesh.new(); k=10; vs=[[b.verts.new(((R+r*cos(j*2*pi/k))*cos(i*2*pi/seg),(R+r*cos(j*2*pi/k))*sin(i*2*pi/seg),r*sin(j*2*pi/k)*flach)) for j in range(k)] for i in range(seg)]
        for i in range(seg):
            for j in range(k): b.faces.new((vs[i][j],vs[(i+1)%seg][j],vs[(i+1)%seg][(j+1)%k],vs[i][(j+1)%k]))
        A={'Z':Matrix(),'X':Matrix.Rotation(pi/2,4,'Y'),'Y':Matrix.Rotation(-pi/2,4,'X')}[ax]
        s.add(b,col,mat,lage(c,rot)@A,60)
    def dreh(s,prof,col,seg=32,mat=0,c=(0,0,0)):
        b=bmesh.new(); vs=[[b.verts.new((r*cos(i*2*pi/seg),r*sin(i*2*pi/seg),z)) for r,z in prof] for i in range(seg)]
        for i in range(seg):
            for j in range(len(prof)-1): b.faces.new((vs[i][j],vs[(i+1)%seg][j],vs[(i+1)%seg][j+1],vs[i][j+1]))
        bmesh.ops.remove_doubles(b,verts=b.verts[:],dist=1e-5); s.add(b,col,mat,Matrix.Translation(c))
def lage(c,rot): return Matrix.Translation(c)@Matrix.Rotation(rot[2],4,'Z')@Matrix.Rotation(rot[1],4,'Y')@Matrix.Rotation(rot[0],4,'X')
L=[]
def fertig(n,m,norm=False,mitte=False):
    if norm: # groesste Ausdehnung 1, steht auf dem Boden
        vs=[v.co for v in m.bm.verts]; lo=[min(v[i] for v in vs) for i in range(3)]; hi=[max(v[i] for v in vs) for i in range(3)]; g=max(hi[i]-lo[i] for i in range(3))
        m.bm.transform(Matrix.Diagonal((1/g,1/g,1/g,1))@Matrix.Translation((-(lo[0]+hi[0])/2,-(lo[1]+hi[1])/2,-lo[2])))
    me=bpy.data.meshes.new(n); m.bm.to_mesh(me); m.bm.free(); me.color_attributes.active_color_index=0; me.color_attributes.render_color_index=0
    for x in MS: me.materials.append(x)
    benutzt=sorted({p.material_index for p in me.polygons})
    if benutzt==[0]: me.materials.pop(index=1)
    elif benutzt==[1]:
        for p in me.polygons: p.material_index=0
        me.materials.pop(index=0)
    o=bpy.data.objects.new(n,me); bpy.context.scene.collection.objects.link(o); L.append(o)
R=random.Random(4)
def misch(a,b,t): t=max(0,min(1,t)); return tuple(a[i]+(b[i]-a[i])*t for i in range(4))
# ---------------------------------------------------------------- Block
m=M(); m.box((0,0,0),(1,1,1),WEISS,.045)
for f in m.bm.faces:
    n=f.normal; a=max(range(3),key=lambda i:abs(n[i])); u,v=[(1,2),(0,2),(0,1)][a]
    for l in f.loops: l[m.uv].uv=(l.vert.co[u]+.5,l.vert.co[v]+.5)
fertig('SM_Block',m)
# ---------------------------------------------------------------- Maschinen: SM_M<i>  und beweglich SM_T<i> (Drehpunkt = Ursprung)
def figur(m,x=0,y=0,hose=BLAU,helm=GELB,arme='hoch',s=1):
    alt=m.T; m.T=alt@Matrix.Translation((x,y,0))@Matrix.Diagonal((s,s,s,1))
    for k in(-1,1): m.box((.03,k*.13,.09),(.30,.19,.18),DUNKEL,.07)
    m.dreh([(0,.14),(.26,.15),(.30,.24),(.30,.52),(.27,.66),(.18,.76),(0,.78)],lambda p:hose if p.z<.5 else CREME)
    for k in(-1,1): m.box((.24,k*.12,.56),(.10,.055,.22),hose,.02)
    m.ball((0,0,.96),.235,HAUT)
    m.dreh([(.33,.98),(.34,1.0),(.25,1.03),(.235,1.12),(.16,1.21),(0,1.245)],helm); m.box((0,0,1.20),(.34,.07,.09),helm,.03)
    for k in(-1,1): m.ball((.215,k*.085,.95),.034,DUNKEL,sub=2)
    for k in(-1,1):
        if arme=='hoch': m.stab((0,k*.27,.62),(.16,k*.33,1.18),.065,CREME); m.ball((.17,k*.33,1.24),.085,HAUT,sub=2)
        else: m.stab((0,k*.27,.62),(.36,k*.27,.52),.065,CREME); m.ball((.40,k*.27,.51),.08,HAUT,sub=2)
    m.T=alt
def rad(m,x,y,z,r,b=.16,f=GELB): m.zyl((x,y,z),r,b,DUNKEL,'Y',bev=.04); m.zyl((x,y,z),r*.5,b+.03,f,'Y',bev=.02,seg=16)
m=M(); figur(m); fertig('SM_M0',m)
m=M(); figur(m,-.95,0,GRUEN,ORANGE,'vorn')
m.box((.15,0,.62),(.95,.70,.10),TUERKIS,.03)
for k in(-1,1): m.box((.15,k*.36,.80),(1.0,.07,.36),TUERKIS,.03,(k*-.18,0,0)); m.stab((-.62,k*.27,.52),(.62,k*.12,.42),.04,HOLZ); m.stab((-.15,k*.27,.55),(-.2,k*.3,.02),.035,STAHL)
m.box((.62,0,.80),(.07,.72,.36),TUERKIS,.03,(0,.3,0)); m.box((-.32,0,.80),(.07,.72,.36),TUERKIS,.03,(0,-.2,0)); rad(m,.62,0,.26,.26); fertig('SM_M1',m)
m=M()
for k in(-1,1):
    m.box((0,k*.5,.36),(2.1,.16,.2),HOLZ); m.stab((-.6,k*.5,.4),(.05,k*.5,1.35),.075,HOLZ); m.stab((.6,k*.5,.4),(.05,k*.5,1.35),.075,HOLZ); m.zyl((.05,k*.5,1.32),.13,.24,STAHL,'Y')
    for x in(-.75,.75): rad(m,x,k*.68,.3,.3,.14,HOLZ)
for x in(-.85,.85,.35): m.box((x,0,.36),(.16,1.0,.16),HOLZ)
m.box((.45,0,1.05),(.14,1.1,.14),ROT,.04); fertig('SM_M2',m)
m=M(); m.zyl((0,0,0),.09,.95,STAHL,'Y'); m.box((-.45,0,0),(1.7,.15,.13),HOLZ); m.dreh([(0,0),(.22,.03),(.32,.16),(.29,.16),(.19,.07),(0,.05)],HOLZ,c=(-1.2,0,.05)); m.box((.42,0,-.18),(.36,.42,.42),DUNKEL,.05); fertig('SM_T2',m)
m=M(); m.box((0,0,.12),(1.3,1.3,.24),GRAU,.05); H=3.0
for i in range(4):
    a,b=(-1 if i&1 else 1)*.26,(-1 if i&2 else 1)*.26; m.stab((a,b,.2),(a,b,H),.045,GELB)
for j in range(6):
    z,w=.25+j*.46,.26
    for p,q in(((-w,-w),(w,-w)),((w,-w),(w,w)),((w,w),(-w,w)),((-w,w),(-w,-w))): m.stab((*p,z),(*q,z+.46),.025,GELB,6); m.stab((*p,z),(*q,z),.025,GELB,6)
m.box((0,0,H+.03),(.72,.72,.1),DUNKEL); fertig('SM_M3',m)
m=M(); m.box((.10,.36,.30),(.55,.42,.52),GELB,.06); m.box((.32,.36,.36),(.14,.36,.30),hx('BFE6F2'),.03)
for k in(-1,1): m.stab((-1.2,k*.15,.1),(2.5,k*.15,.1),.04,GELB)
m.stab((0,0,.45),(2.5,0,.32),.04,GELB); m.stab((0,0,.45),(-1.2,0,.1),.035,GELB)
for j in range(9): x=.1+j*.28; [m.stab((x,k*.15,.1),(x+.14,0,.44-j*.012),.02,GELB,6) for k in(-1,1)]
m.box((-1.05,0,-.05),(.5,.5,.45),GRAU,.05); m.stab((2.2,0,.1),(2.2,0,-.75),.018,DUNKEL,6); m.ring((2.2,0,-.84),.09,.03,ROT,'Y',seg=20); fertig('SM_T3',m)
m=M(); m.box((0,0,.5),(2.7,.75,.18),DUNKEL)
for x in(.95,-.35,-.95):
    for k in(-1,1): rad(m,x,k*.48,.33,.33,.24,GRAU)
m.box((.98,0,1.0),(.78,1.05,.95),ORANGE,.09); m.box((1.30,0,1.18),(.18,.88,.42),hx('BFE6F2'),.05); m.box((1.38,0,.66),(.14,1.05,.24),STAHL,.04)
for k in(-1,1): m.ball((1.40,k*.36,.80),.09,hx('FFF3C4'),(.5,1,1),2,1); m.box((.98,k*.52,1.2),(.42,.04,.34),hx('BFE6F2'),.01)
m.box((.98,0,1.52),(.2,.6,.09),GELB,.03,mat=1); fertig('SM_M4',m)
m=M(); m.box((.85,0,.10),(1.75,1.05,.12),GRAU)
for k in(-1,1): m.box((.85,k*.52,.42),(1.75,.09,.62),ORANGE,.03)
m.box((1.70,0,.48),(.10,1.1,.76),ORANGE,.03)
for x in(.35,.85,1.35): [m.box((x,k*.58,.40),(.09,.06,.56),GELB,.02) for k in(-1,1)]
for i in range(5): m.box((.35+R.random()*1.1,R.uniform(-.25,.25),.3+R.random()*.35),(.36,.36,.36),CREME,.04,(R.random(),R.random(),R.random()))
fertig('SM_T4',m)
m=M(); m.ball((0,0,0),.36,WEISS,(1.15,1,.55)); m.ball((.34,0,-.02),.13,DUNKEL,sub=2); m.ball((.43,0,-.02),.06,hx('5CE1FF'),sub=2,mat=1)
for a in(1,3,5,7):
    x,y=cos(a*pi/4),sin(a*pi/4); m.stab((x*.2,y*.2,.05),(x*.8,y*.8,.12),.05,ORANGE); m.zyl((x*.8,y*.8,.15),.08,.2,DUNKEL); m.ring((x*.8,y*.8,.2),.36,.03,ORANGE,seg=28)
    for w in(0,pi/2): m.box((x*.8,y*.8,.27),(.66,.07,.02),GRAU,.005,(0,0,a+w))
m.stab((0,0,-.15),(0,0,-.5),.03,DUNKEL); fertig('SM_M5',m)
m=M(); m.zyl((0,0,.1),1.0,.2,GRAU); m.zyl((0,0,.22),.7,.08,DUNKEL); m.box((-.8,0,1.2),(.22,.3,2.1),ROT,.04)
for z in(.8,1.4,2.0): m.box((-.6,0,z),(.35,.1,.07),STAHL,.02)
for i in range(8): m.box((.86*cos(i*pi/4+.39),.86*sin(i*pi/4+.39),.21),(.2,.12,.04),GELB,.01,(0,0,i*pi/4+.39))
fertig('SM_M6',m)
m=M(); m.dreh([(0,.18),(.26,.18),(.36,.45),(.40,1.0),(.34,1.55),(.20,1.95),(0,2.25)],lambda p:ROT if p.z>1.5 or p.z<.46 else WEISS); m.dreh([(0,.0),(.24,.0),(.16,.2),(0,.2)],DUNKEL)
for a in(0,1,2): m.box((.44*cos(a*2*pi/3),.44*sin(a*2*pi/3),.34),(.40,.07,.6),ROT,.03,(0,.25,a*2*pi/3))
m.zyl((.36,0,1.2),.17,.1,GELB,'X'); m.zyl((.38,0,1.2),.12,.12,hx('9FE0F5'),'X'); m.ball((0,0,-.12),.17,hx('FFB13B'),(1,1,1.7),2,1); fertig('SM_T6',m)
def krater(p): 
    n=noise.noise(p*3); c=noise.cell(p*4); return misch(hx('D8D4C8'),hx('8E8C88'),.5+n*.9)
def beule(p): return 1+.035*noise.noise(p*3.1)-.03*max(0,noise.noise(p*5+Vector((3,1,2)))-.25)
m=M(); m.zyl((0,0,.12),.85,.24,LILA); 
for k in(-1,1): m.stab((0,k*.6,.2),(0,k*.24,1.6),.09,LILA); m.zyl((0,k*.27,1.6),.17,.14,GELB,'Y')
fertig('SM_M7',m)
m=M(); m.zyl((0,0,0),.1,.5,STAHL,'Y'); m.stab((0,0,0),(1.15,0,0),.06,STAHL); m.stab((0,0,0),(-.6,0,0),.08,STAHL); m.box((-.75,0,0),(.4,.36,.5),DUNKEL,.06); m.ball((1.5,0,0),.42,krater,sub=4,form=beule); m.ring((1.5,0,0),.44,.05,GELB,'Y'); fertig('SM_T7',m)
def erde(p):
    n=noise.fractal(p*1.6+Vector((5,2,1)),1,2,5); eis=abs(p.z)+n*.12
    if eis>.86: return hx('F7FBFF')
    return misch(hx('4E9A45'),hx('C9A968'),(n-.05)*3+.3*(1-abs(p.z)*2)) if n>.04 else misch(hx('1C5FA8'),hx('3FA3D6'),(n+.35)*2.4)
m=M(); m.box((0,0,.2),(1.7,1.7,.4),STAHL,.08)
for a in(-1,1):
    for b in(-1,1): m.zyl((a*.66,b*.66,1.3),.1,2.2,GRAU)
m.box((0,0,2.5),(1.7,1.7,.32),ORANGE,.08); m.ball((0,0,1.0),.52,erde,sub=5,form=lambda p:1); fertig('SM_M8',m)
m=M(); m.box((0,0,0),(1.45,1.45,.22),DUNKEL,.05); m.zyl((0,0,.4),.2,.8,GRAU)
for i in range(5): m.box((-.58+i*.29,0,-.1),(.13,1.46,.05),GELB,.01)
fertig('SM_T8',m)
def stern(m,c,r,col,z=5,d=.5,mat=1):
    b=bmesh.new(); o=b.verts.new((0,0,r*d*.5)); u=b.verts.new((0,0,-r*d*.5)); k=[b.verts.new(((r if i%2==0 else r*.45)*cos(i*pi/z),(r if i%2==0 else r*.45)*sin(i*pi/z),0)) for i in range(2*z)]
    for i in range(2*z): b.faces.new((o,k[i],k[(i+1)%(2*z)])); b.faces.new((u,k[(i+1)%(2*z)],k[i]))
    m.add(b,col,mat,Matrix.Translation(c),10)
m=M(); m.box((0,0,.15),(1.3,1.0,.3),HOLZ,.05); m.box((0,0,.48),(.6,.5,.4),STAHL,.08); m.box((.08,0,.82),(1.25,.62,.32),DUNKEL,.08); m.zyl((.82,0,.86),.16,.5,DUNKEL,'X',r2=.03)
stern(m,(.08,0,1.12),.46,hx('FFD23C')); m.stab((-.95,0,.1),(-.95,0,1.6),.1,STAHL); fertig('SM_M9',m)
m=M(); m.zyl((0,0,0),.15,.34,GELB,'Y'); m.stab((0,0,0),(1.05,0,0),.065,HOLZ); m.box((1.05,0,-.02),(.36,.36,.62),ROT,.06); m.box((1.05,0,-.3),(.4,.4,.1),STAHL,.03); fertig('SM_T9',m)
m=M(); m.zyl((0,0,.12),.8,.24,DUNKEL)
for i in range(3): a=i*2*pi/3+pi/3; m.stab((.65*cos(a),.65*sin(a),.2),(.95*cos(a),.95*sin(a),1.0),.07,TUERKIS); m.stab((.95*cos(a),.95*sin(a),1.0),(.62*cos(a),.62*sin(a),1.35),.06,TUERKIS); m.ball((.62*cos(a),.62*sin(a),1.35),.1,hx('6AF0E0'),sub=2,mat=1)
m.ball((0,0,1.35),.36,hx('050508')); fertig('SM_M10',m)
def spirale(m,n,arme,rmax,dick,farben,groesse,mat=1,kern=.22,wind=3.4,rr=None):
    r_=rr or random.Random(9)
    for i in range(n):
        t=r_.random()**.6; a=(i%arme)*2*pi/arme+t*wind+r_.gauss(0,.16+.1*(1-t)); r=.12+t*(rmax-.12); q=groesse*r_.uniform(.6,1.5)
        b=bmesh.new(); bmesh.ops.create_cube(b,size=q); m.add(b,r_.choice(farben),mat,lage((r*cos(a),r*sin(a),r_.gauss(0,dick*(1-t*.6))),(r_.random()*3,r_.random()*3,0)))
    if kern: m.ball((0,0,0),kern,hx('FFE9B8'),(1,1,.6),3,mat)
m=M(); spirale(m,150,2,.95,.012,[hx(x) for x in('FF8A3C','FFC46B','FF5A3C','FFF0D0')],.055,kern=0); m.ring((0,0,0),.50,.05,hx('FFB45A'),mat=1,flach=.3); fertig('SM_T10',m)
m=M(); m.box((0,0,.15),(1.7,1.7,.3),DUNKEL,.06); m.box((0,0,.32),(1.35,1.35,.05),hx('6AF0E0'),.01,mat=1)
for a in(-1,1):
    for b in(-1,1): m.box((a*.76,b*.76,1.15),(.12,.12,1.9),WEISS,.03)
for k in(-1,1): m.box((k*.76,0,2.1),(.12,1.6,.12),WEISS,.03); m.box((0,k*.76,2.1),(1.6,.12,.12),WEISS,.03)
for i,c in enumerate((ROT,GELB,BLAU)): m.zyl((-.98,-.5+i*.5,1.5),.2,.16,c,'X')
m.box((.86,0,.18),(.1,.6,.2),hx('7CFFB0'),.02,mat=1); fertig('SM_M11',m)
m=M(); m.box((0,0,0),(.4,.4,.3),ORANGE,.05); m.zyl((0,0,-.25),.03,.24,STAHL,r2=.12,bev=0); m.box((0,0,.1),(1.5,.09,.09),GRAU,.02); m.ball((0,0,-.38),.06,hx('6AF0E0'),sub=2,mat=1); fertig('SM_T11',m)

# ---------------------------------------------------------------- Werke SM_W<i>, bewegliches Teil SM_V<i>, Waren SM_I<i>, Turmtraeger
ZIEGEL,GLUT,EISEN=hx('A8492F'),hx('FF8A2A'),hx('5E6672')
m=M(); m.box((0,0,.15),(3.0,2.6,.3),GRAU,.05); m.dreh([(0,.3),(1.05,.3),(1.0,1.2),(.78,2.3),(.62,3.0),(.70,3.1),(.70,3.25),(.45,3.25),(.45,3.0),(0,3.0)],lambda p:misch(ZIEGEL,hx('C4623F'),.5+noise.cell(p*5)*.8),20)
for z,r in((.75,1.05),(1.6,.93),(2.4,.79)): m.ring((0,0,z),r,.05,EISEN,flach=1.4)
m.box((.98,0,.62),(.34,.8,.75),DUNKEL,.08); m.box((1.13,0,.58),(.10,.52,.50),GLUT,.04,mat=1); m.box((1.45,0,.33),(.9,.26,.10),GLUT,.03,mat=1); m.box((1.45,.2,.36),(1,.10,.16),EISEN,.02); m.box((1.45,-.2,.36),(1,.10,.16),EISEN,.02); m.zyl((0,0,3.2),.44,.06,GLUT,bev=0,mat=1)
m.zyl((-1.0,-.75,1.9),.24,3.4,EISEN,r2=.18,bev=.02); m.zyl((-1.0,-.75,3.6),.25,.16,ROT)
for i in range(16): m.ball((-.9+R.uniform(-.35,.35),.95+R.uniform(-.25,.25),.36+R.random()*.35),R.uniform(.12,.2),misch(hx('8A4A34'),DUNKEL,R.random()),sub=1)
fertig('SM_W0',m)
m=M(); m.box((0,0,.15),(2.4,2.2,.3),GRAU,.05); m.box((0,0,.62),(1.1,1.1,.7),TUERKIS,.06); m.box((.0,0,1.02),(.8,.8,.12),EISEN,.03)
for k in(-1,1): m.zyl((0,k*.62,1.5),.11,2.3,EISEN); m.box((0,k*.62,2.62),(.36,.3,.22),TUERKIS,.04)
m.box((0,0,2.75),(.6,1.6,.34),TUERKIS,.07); m.ring((-.42,0,2.75),.52,.06,GELB,'X'); [m.stab((-.42,0,2.75),(-.42,.5*cos(a*pi/3),2.75+.5*sin(a*pi/3)),.03,GELB,6) for a in range(6)]
m.box((.95,.2,.52),(.62,.9,.45),HOLZ,.03)
for i in range(26): x,y,z=.95+R.uniform(-.24,.24),.2+R.uniform(-.36,.36),.75+R.random()*.14; m.zyl((x,y,z),.035,.16,EISEN,seg=8,bev=0,rot=(R.random()*3,R.random()*3,0)); m.ball((x,y,z+.05),.06,EISEN,sub=1)
fertig('SM_W1',m)
m=M(); m.zyl((0,0,.0),.16,.9,EISEN); m.box((0,0,-.45),(.62,.9,.24),ORANGE,.05); m.box((0,0,-.60),(.4,.5,.08),DUNKEL,.02); fertig('SM_V1',m)
m=M(); m.box((0,0,.15),(3.4,2.0,.3),GRAU,.05)
for k in(-1,1): m.box((0,k*.80,1.0),(.75,.26,1.5),ROT,.06); m.box((0,k*.80,1.82),(.9,.32,.16),GELB,.04); m.box((0,k*.68,.62),(3.2,.10,.16),EISEN,.02)
for x in(-1.4,-1.0,-.6,.6,1.0,1.4): m.zyl((x,0,.62),.08,1.3,STAHL,'Y',seg=14)
m.zyl((0,0,.62),.24,1.35,STAHL,'Y'); m.box((-.75,0,.80),(1.2,.95,.14),GLUT,.03,mat=1); m.box((.85,0,.76),(1.3,.98,.05),hx('C96A3A'),.01)
for i in range(4): m.box((1.0,-1.35,.05+i*.07),(1.2,.7,.05),misch(EISEN,STAHL,R.random()),.01,(0,0,R.uniform(-.06,.06)))
fertig('SM_W2',m)
m=M(); m.zyl((0,0,0),.27,1.35,STAHL,'Y',seg=20); [m.box((.25*cos(a*pi/3),0,.25*sin(a*pi/3)),(.06,1.3,.06),EISEN,.01,(0,-a*pi/3,0)) for a in range(6)]; fertig('SM_V2',m)
def ibalken(m,l,b,h,c,o=(0,0,0),t=.18): m.box((o[0],o[1],o[2]+h/2*(1-t/2)),(l,b,h*t/2*1.2),c,.008); m.box((o[0],o[1],o[2]-h/2*(1-t/2)),(l,b,h*t/2*1.2),c,.008); m.box(o,(l,b*t,h),c,.004)
TB=hx('9A7657')
m=M(); m.box((0,0,.15),(3.2,2.4,.3),GRAU,.05)
for x in(-1.1,1.1):
    for k in(-1,1): m.stab((x,k*.5,.3),(x,k*.18,.82),.07,HOLZ)
    m.box((x,0,.86),(.2,1.1,.14),HOLZ,.03)
ibalken(m,2.7,.34,.36,TB,(0,0,1.12))
for i in range(9): [m.ball((-1.2+i*.3,k*.12,1.31),.035,hx('6E5440'),sub=1) for k in(-1,1)]
for k in(-1,1): m.box((k*1.42,0,1.35),(.13,.13,2.4),BLAU,.03)
m.box((0,0,2.55),(3.0,.22,.22),BLAU,.04)
for i in range(3): ibalken(m,2.4,.22,.22,TB,(0,-1.0+(i%2)*.28-.14,.42+(i//2)*.24))
fertig('SM_W3',m)
m=M(); m.box((0,0,0),(.42,.40,.30),GELB,.05); m.zyl((0,0,-.35),.05,.5,STAHL); m.box((0,0,-.66),(.26,.22,.26),DUNKEL,.04); m.ball((0,0,-.82),.08,GLUT,sub=2,mat=1); fertig('SM_V3',m)
m=M(); b=bmesh.new(); bmesh.ops.create_cube(b,size=1)
for v in b.verts: v.co=Vector((v.co.x*(1 if v.co.z<0 else .82),v.co.y*(.46 if v.co.z<0 else .32),v.co.z*.3))
bmesh.ops.bevel(b,geom=b.edges[:],offset=.03,segments=2,profile=.6,affect='EDGES'); m.add(b,GLUT,1); fertig('SM_I0',m)
m=M(); m.zyl((0,0,-.12),.17,.72,hx('8A929C'),bev=.03); m.dreh([(0,.56),(.16,.54),(.29,.44),(.35,.28),(.35,.22),(0,.22)],hx('A9B1BA'),28); fertig('SM_I1',m)
m=M(); m.box((0,0,0),(1.0,.72,.07),hx('7F8894'),.02); [m.zyl((x*.41,y*.28,.0),.045,.09,DUNKEL,bev=0,seg=12) for x in(-1,-.33,.33,1) for y in(-1,1)]; fertig('SM_I2',m)
m=M(); ibalken(m,1.0,.26,.28,TB); [m.ball((x*.42,y*.085,.14),.026,hx('6E5440'),sub=1) for x in(-1,-.5,0,.5,1) for y in(-1,1)]; fertig('SM_I3',m)
m=M(); ibalken(m,1,1,1,WEISS,(0,0,0),.34); fertig('SM_Traeger',m)
# ---------------------------------------------------------------- Vergleichsobjekte SM_D<i>, groesste Ausdehnung 1
D=[]
def ding(f): D.append(f); return f
@ding
def ameise(m):
    c=hx('7A3522'); m.ball((-.62,0,.34),.30,c,(1.25,.9,.85)); m.ball((-.12,0,.32),.16,c,(1.3,.8,.8)); m.ball((.26,0,.38),.20,c,(1,.95,.85))
    for k in(-1,1):
        m.ball((.38,k*.12,.44),.05,DUNKEL,sub=2); m.stab((.36,k*.08,.5),(.62,k*.2,.72),.018,c); m.stab((.62,k*.2,.72),(.86,k*.22,.60),.018,c)
        for x,d in((-.22,-.35),(-.10,.02),(.02,.38)): m.stab((x,k*.1,.3),(x+d*.5,k*.36,.5),.025,c); m.stab((x+d*.5,k*.36,.5),(x+d,k*.58,.0),.02,c)
@ding
def wuerfel(m):
    m.box((0,0,.5),(1,1,1),WEISS,.12)
    P={1:[(0,0)],2:[(-1,-1),(1,1)],3:[(-1,-1),(0,0),(1,1)],4:[(-1,-1),(1,1),(-1,1),(1,-1)],5:[(-1,-1),(1,1),(-1,1),(1,-1),(0,0)],6:[(-1,-1),(-1,0),(-1,1),(1,-1),(1,0),(1,1)]}
    for n,f in((1,lambda u,v:((u,v,1.0),(1,1,.12))),(2,lambda u,v:((.5,u,.5+v),(.12,1,1))),(5,lambda u,v:((-.5,u,.5+v),(.12,1,1))),(3,lambda u,v:((u,.5,.5+v),(1,.12,1))),(4,lambda u,v:((u,-.5,.5+v),(1,.12,1)))):
        for u,v in P[n]: c,sk=f(u*.25,v*.25); m.ball(c,.095,ROT if n==1 else DUNKEL,sk,2)
@ding
def muenze(m):
    m.T=lage((0,0,.5),(0,.12,0)); m.zyl((0,0,0),.5,.09,hx('D9A62B'),'X',seg=48); m.ring((0,0,0),.43,.02,hx('F3CB57'),'X'); m.ring((0,0,0),.44,.045,hx('F3CB57'),'X',flach=1.3)
    for k in(-1,1): m.box((k*.045,0,0),(.035,.10,.5),hx('F3CB57'),.01); m.box((k*.045,.08,.18),(.035,.2,.1),hx('F3CB57'),.01,(.6,0,0))
@ding
def streichholz(m): m.T=lage((0,0,.06),(0,-.10,.5)); m.box((0,0,0),(1,.055,.055),hx('E3BE86'),.006); m.ball((.5,0,0),.06,ROT,(1.5,1,1))
@ding
def tasse(m): m.dreh([(0,.0),(.30,.0),(.34,.05),(.36,.75),(.33,.78),(.30,.75),(.28,.60),(0,.60)],lambda p:hx('5A3420') if p.z<.61 and p.z>.59 and p.x**2+p.y**2<.08 else TUERKIS); m.zyl((0,0,.62),.295,.02,hx('5A3420'),bev=0); m.ring((.40,0,.40),.19,.05,TUERKIS,'Y')
@ding
def flasche(m): g=hx('2F8F5B'); m.dreh([(0,0),(.15,0),(.17,.03),(.17,.58),(.15,.68),(.06,.80),(.055,.95),(0,.95)],g); m.zyl((0,0,.965),.07,.06,ROT); m.zyl((0,0,.34),.174,.28,CREME,bev=.005); m.zyl((0,0,.34),.176,.08,ORANGE,bev=.005)
@ding
def katze(m):
    c=hx('E08A3C'); w=WEISS; m.ball((-.15,0,.32),.26,c,(1.15,.85,1.1)); m.ball((.05,0,.50),.19,c,(.9,.85,1.4)); m.ball((.14,0,.45),.13,w,(.8,.8,1.5)); m.ball((.16,0,.82),.19,c,(1,1.05,.92))
    for k in(-1,1):
        m.zyl((.12,k*.12,1.0),.08,.17,c,r2=.005,bev=0,seg=12); m.ball((.325,k*.075,.85),.035,hx('3C7A3A'),sub=2); m.stab((.13,k*.1,.45),(.18,k*.1,.05),.055,c); m.ball((.21,k*.1,.05),.065,w,(1.3,1,.8),2); m.ball((-.12,k*.2,.12),.13,c,(1.3,.7,.9))
        for z in(.74,.78): m.stab((.32,k*.05,.76),(.36,k*.26,z),.006,w,4)
    m.ball((.34,0,.77),.03,hx('D9686A'),sub=2); m.ball((.31,0,.745),.06,w,(1,1.3,.7),2)
    q=[(-.4,0,.12),(-.58,.05,.14),(-.66,.1,.28),(-.62,.12,.44),(-.66,.12,.56)]
    for a,b in zip(q,q[1:]): m.stab(a,b,.05,c); m.ball(b,.05,c,sub=2)
@ding
def stuhl(m):
    m.box((0,0,.48),(.48,.48,.05),ROT,.02)
    for a in(-1,1):
        for b in(-1,1): m.box((a*.2,b*.2,.23),(.05,.05,.46),HOLZ,.01)
    for b in(-1,1): m.box((-.21,b*.2,.76),(.05,.05,.54),HOLZ,.01)
    for z in(.68,.82,.96): m.box((-.21,0,z),(.03,.40,.08),HOLZ,.01)
@ding
def mensch(m):
    h=hx('E2AE86'); j=hx('34507A'); t=hx('D9A441')
    for k in(-1,1): m.box((.03,k*.06,.02),(.15,.065,.045),WEISS,.02); m.stab((0,k*.06,.04),(0,k*.055,.48),.05,j); m.stab((0,k*.13,.80),(0,k*.17,.60),.034,t); m.stab((0,k*.17,.60),(.04,k*.17,.45),.026,h); m.ball((.05,k*.17,.43),.032,h,sub=2)
    m.dreh([(0,.45),(.11,.46),(.105,.6),(.13,.78),(.09,.84),(0,.85)],t); m.stab((0,0,.82),(0,0,.89),.035,h); m.ball((0,0,.94),.068,h,(1,.88,1.12)); m.ball((-.014,0,.965),.072,hx('4A2E1E'),(1,.95,.9))
@ding
def auto(m):
    c=hx('2FA7A0'); m.box((0,0,.17),(1,.42,.16),c,.05); m.box((-.05,0,.29),(.52,.36,.15),hx('BFE6F2'),.05); m.box((-.05,0,.365),(.40,.34,.03),c,.015)
    for x in(-.31,.31):
        for k in(-1,1): rad(m,x,k*.19,.09,.09,.07,GRAU)
    for k in(-1,1): m.ball((.49,k*.14,.18),.035,hx('FFF3C4'),(.5,1,1),2,1); m.ball((-.49,k*.14,.18),.03,hx('FF4A3A'),(.5,1.2,1),2,1)
@ding
def haus(m):
    m.box((0,0,.28),(.74,.60,.56),CREME,.01)
    for k in(-1,1): m.box((0,k*.19,.70),(.86,.50,.05),ROT,.01,(k*-.75,0,0))
    b=bmesh.new(); v=[b.verts.new(p) for p in((-.36,-.3,.55),(-.36,.3,.55),(-.36,0,.84),(.36,-.3,.55),(.36,.3,.55),(.36,0,.84))]
    for f in((0,2,1),(3,4,5),(0,3,5,2),(1,2,5,4),(0,1,4,3)): b.faces.new([v[i] for i in f])
    bmesh.ops.recalc_face_normals(b,faces=b.faces[:]); m.add(b,CREME)
    m.box((.375,0,.16),(.03,.15,.32),HOLZ,.008); m.box((-.2,.15,.82),(.1,.1,.26),hx('8C4A3A'),.01)
    for y in(-.18,.18): m.box((.375,y,.30),(.02,.13,.15),hx('FFE08A'),.005,mat=1)
    for x in(-.2,.2):
        for k in(-1,1): m.box((x,k*.305,.30),(.16,.02,.17),hx('FFE08A'),.005,mat=1)
@ding
def baum(m):
    m.zyl((0,0,.2),.05,.42,HOLZ,r2=.035,bev=0); r=random.Random(3)
    for i in range(11): a=i*2.4; d=.17*(i%4>0); m.ball((d*cos(a),d*sin(a),.48+i*.035),.19-.004*i,misch(hx('4E9A3F'),hx('83BF4C'),i/11),sub=3,form=lambda p:1+.12*noise.noise(p*3))
@ding
def windrad(m):
    m.zyl((0,0,.33),.022,.66,WEISS,r2=.013,bev=0); m.box((.0,0,.67),(.10,.035,.04),WEISS,.012); m.ball((.06,0,.67),.022,ROT,sub=2)
    for i in range(3): a=i*2*pi/3+.3; m.box((.06,.165*sin(a),.67+.165*cos(a)),(.008,.026,.30),WEISS,.003,(-a,0,0))
@ding
def eiffel(m):
    c=hx('8A6B4F'); br=lambda z:.20*math.exp(-z*3.4)+.012
    zs=[i/16*.92 for i in range(17)]
    for a,b in zip(zs,zs[1:]):
        for i in range(4):
            x,y=(1,1,-1,-1)[i],(1,-1,-1,1)[i]; X,Y=(1,-1,-1,1)[i],(-1,-1,1,1)[i]
            m.stab((x*br(a),y*br(a),a),(x*br(b),y*br(b),b),.014*(1-a)+.004,c,6)
            if a>.12: m.stab((x*br(a),y*br(a),a),(X*br(b),Y*br(b),b),.004,c,5); m.stab((X*br(a),Y*br(a),a),(x*br(b),y*br(b),b),.004,c,5)
    for z in(.13,.30,.80): m.box((0,0,z),(2.3*br(z)+.02,2.3*br(z)+.02,.018),c,.004)
    m.stab((0,0,.9),(0,0,1),.004,c)
    for i in range(4): m.T=Matrix.Rotation(i*pi/2,4,'Z'); [m.stab((.18,.13*cos(k*pi/8),.115*sin(k*pi/8)),(.18,.13*cos((k+1)*pi/8),.115*sin((k+1)*pi/8)),.006,c,5) for k in range(8)]
    m.T=Matrix()
@ding
def burj(m):
    c=hx('B9C8D6')
    for i in range(12):
        z0=i*.072; r=.115*(1-i/12)**.8+.012
        for k in range(3):
            q=r*(1-.12*((i+k)%3)); a=k*2*pi/3; m.zyl((q*.55*cos(a),q*.55*sin(a),(z0+.075)/2),q*.5,z0+.075,misch(c,hx('7F98B3'),(i%2)*.5),bev=.002,seg=12)
    m.stab((0,0,.85),(0,0,1),.005,WEISS); m.zyl((0,0,.008),.19,.016,GRAU,bev=.003)
def berg(m,seed,schnee,fels,gruen,zack=1):
    b=bmesh.new(); bmesh.ops.create_grid(b,x_segments=70,y_segments=70,size=.5); o=Vector((seed,seed*2.1,0))
    for v in b.verts:
        r=v.co.length*2; h=max(0,1-r); g=abs(noise.fractal(v.co*5+o,1,2.1,6)); v.co.z=max(0,h**1.25*.62-g*.26*zack*min(1,h*2.5)*(1 if r>.12 else r/.12))
    bmesh.ops.delete(b,geom=[v for v in b.verts if v.co.xy.length>.5],context='VERTS')
    m.add(b,lambda p:WEISS if p.z+noise.noise(p*25)*.05>schnee else misch(gruen,fels,p.z*6+noise.noise(p*14)*.6),scharf=25)
@ding
def zugspitze(m): berg(m,3,.40,hx('8D8F92'),hx('5C8F4A'))
@ding
def everest(m): berg(m,8,.20,hx('6C6F7C'),hx('7A766C'),1.25)
@ding
def stadt(m):
    r=random.Random(5); m.zyl((0,0,.012),.5,.024,hx('6F7F6A'),seg=48,bev=.004)
    for x in range(-10,11):
        for y in range(-10,11):
            d=math.hypot(x,y)/21
            if d>.46 or x%5==0 or y%5==0: continue
            h=.02+.24*max(0,1-d*2.6)**2*r.uniform(.4,1.4)+r.random()*.02; m.box((x/21,y/21,.02+h/2),(.036,.036,h),r.choice((CREME,GRAU,hx('B8C7D3'),hx('D9A58A'),WEISS)),.002)
            if r.random()<.4: m.box((x/21,y/21,.02+h*.7),(.0375,.0375,h*.12),hx('FFE08A'),0,mat=1)
@ding
def hurrikan(m):
    r=random.Random(2)
    for i in range(420): t=r.random()**.7; a=(i%4)*pi/2+t*5+r.gauss(0,.2); d=.06+t*.43; m.ball((d*cos(a),d*sin(a),.05-.03*t+r.random()*.01),.036*(1.15-t*.7),misch(WEISS,hx('B9CBDD'),t+r.random()*.2),(1.5,1,.45),1,rot=(0,0,a+pi/2))
@ding
def mond(m): m.ball((0,0,.5),.5,krater,sub=6,form=beule)
@ding
def welt(m):
    m.ball((0,0,.5),.49,erde,sub=6); r=random.Random(6)
    for i in range(70):
        v=Vector((r.gauss(0,1),r.gauss(0,1),r.gauss(0,.7))).normalized(); q=v.to_track_quat('Z','Y').to_euler(); m.ball(Vector((0,0,.5))+v*.497,.045*r.uniform(.5,1.3),WEISS,(1.7,1,.12),2,rot=tuple(q))
@ding
def saturn(m):
    m.T=lage((0,0,.25),(.35,0,0)); b=[hx('E3C78F'),hx('C9A56B'),hx('EBD9AE'),hx('B98F5A')]; m.ball((0,0,0),.24,lambda p:misch(b[int((p.z+1)*6)%4],b[int((p.z+1)*6+1)%4],((p.z+1)*6)%1),(1,1,.92),6)
    for R_,c in((.31,'CDB487'),(.35,'E6D3A6'),(.39,'A98C62'),(.44,'D8C295'),(.485,'B59B70')): m.ring((0,0,0),R_,.017,hx(c),flach=.12,seg=96)
def sonnig(a,b,c,f=5): return lambda p: misch(misch(hx(a),hx(b),.5+noise.fractal(p*f,1,2,5)*.9),hx(c),max(0,noise.noise(p*f*.7+Vector((9,9,9)))-.25)*3)
def sonnenball(m,cols,zack=0,f=5): m.ball((0,0,.5),.46,sonnig(*cols,f),sub=6,mat=1,form=lambda p:1+zack*noise.fractal(p*2.2,1,2,4))
@ding
def sonne(m):
    sonnenball(m,('FFB21E','FF8416','FFF0A0'))
    for i,(a,b) in enumerate(((.3,.6),(1.9,-.3),(3.6,.4),(5,-.6))): v=Vector((cos(a)*cos(b),sin(a)*cos(b),sin(b))); m.ring(Vector((0,0,.5))+v*.45,.06,.012,hx('FF9A3C'),mat=1,rot=tuple((v.orthogonal()).to_track_quat('Z','Y').to_euler()),seg=24)
@ding
def rigel(m): sonnenball(m,('8FC6FF','4F8BFF','F2FAFF'))
@ding
def beteigeuze(m): sonnenball(m,('FF5A26','B8240F','FFB067'),.10,3)
@ding
def system(m):
    m.ball((0,0,.06),.055,hx('FFD23C'),mat=1)
    for i,(r,g,c) in enumerate(((.09,.008,'B9A58F'),(.125,.012,'E8C68A'),(.165,.013,'3FA3D6'),(.205,.010,'D9603A'),(.29,.034,'D9A877'),(.37,.028,'E6D3A6'),(.435,.020,'9FE0E8'),(.485,.020,'3F62D6'))): a=i*2.3; m.ring((0,0,.06),r,.0018,hx('8FA3C0'),mat=1,seg=96); m.ball((r*cos(a),r*sin(a),.06),g,hx(c),sub=3); i==5 and m.ring((r*cos(a),r*sin(a),.06),.045,.006,hx('E6D3A6'),flach=.2)
@ding
def heliosphaere(m):
    m.ball((0,0,.5),.03,hx('FFE070'),mat=1); r=random.Random(8)
    for i in range(900): v=Vector((r.gauss(0,1),r.gauss(0,1),r.gauss(0,1))).normalized(); s=1+.55*max(0,-v.x); m.box((v.x*.3*s-.05,v.y*.3,.5+v.z*.3),(.010,)*3,misch(hx('5CA8FF'),hx('B07CFF'),(v.x+1)/2),0,(r.random(),r.random(),0),1)
@ding
def lichtjahr(m):
    m.stab((-.5,0,.1),(.46,0,.1),.012,hx('FFF6C8'),mat=1); m.zyl((.465,0,.1),.035,.08,hx('FFF6C8'),'X',r2=.001,bev=0,mat=1)
    for i in range(13): m.box((-.5+i*.08,0,.1),(.006,.05 if i%12 else .12,.05 if i%12 else .12),ORANGE,.001)
def wolke(m,n,r,cols,g,f,ki=1):
    for i in range(n):
        v=f(r); h=g*r.uniform(.5,1.5); b=bmesh.new(); bmesh.ops.create_cube(b,size=h); m.add(b,cols(v,r),ki,lage(v,(r.random()*3,r.random()*3,0)))
@ding
def nebel(m):
    r=random.Random(12); K=[Vector((r.gauss(0,.14),r.gauss(0,.12),.4+r.gauss(0,.09))) for _ in range(12)]; C=[hx(x) for x in('E8508C','9B4FD9','4F7BE8','F29A5C')]
    wolke(m,1500,r,lambda v,r:misch(C[int((noise.noise(v*4)+1)*2)%4],WEISS,r.random()**4),.016,lambda r:r.choice(K)+Vector((r.gauss(0,.055),r.gauss(0,.055),r.gauss(0,.05))))
    for k in K[:6]: m.ball(k,.016,WEISS,sub=2,mat=1)
@ding
def haufen(m): r=random.Random(13); wolke(m,1100,r,lambda v,r:r.choice([hx('FFE2A8'),hx('FFC27A'),WEISS,hx('BFD8FF')]),.011,lambda r:Vector((r.gauss(0,1),r.gauss(0,1),r.gauss(0,1))).normalized()*(.48*r.random()**1.9)+Vector((0,0,.5)))
@ding
def zwerg(m): r=random.Random(14); wolke(m,900,r,lambda v,r:r.choice([hx('BFD8FF'),hx('8FB4FF'),WEISS,hx('FFB0D0')]),.011,lambda r:Vector((r.gauss(0,.17),r.gauss(0,.09),.2+r.gauss(0,.05))))
@ding
def milch(m): m.T=lage((0,0,.2),(.3,.1,0)); spirale(m,1700,4,.5,.018,[hx(x) for x in('BFD8FF','8FB4FF','FFFFFF','FFD9A0','E58FB0')],.0085,kern=.075,wind=4.4,rr=random.Random(15))
@ding
def andromeda(m): m.T=lage((0,0,.25),(.6,-.15,0)); spirale(m,1700,2,.5,.014,[hx(x) for x in('FFD9C0','D9B0FF','FFFFFF','A98CFF','FFB98C')],.0085,kern=.09,wind=7.5,rr=random.Random(16))
@ding
def ghaufen(m):
    r=random.Random(17)
    for i in range(26): m.T=lage((r.gauss(0,.2),r.gauss(0,.2),.4+r.gauss(0,.14)),(r.random()*3,r.random()*3,0)); q=random.Random(i); spirale(m,45,2,.075*r.uniform(.5,1.2),.004,[hx(r.choice(('BFD8FF','FFD9A0','E5B0FF'))),WEISS],.008,kern=.013,wind=4,rr=q)
@ding
def netz(m):
    r=random.Random(18); P=[Vector((r.random(),r.random(),r.random()))-Vector((.5,.5,0)) for _ in range(60)]
    for i,p in enumerate(P):
        m.ball(p,.012*r.uniform(.6,1.8),hx('FFD9F5'),sub=1,mat=1)
        for q in sorted(P,key=lambda q:(q-p).length)[1:4]:
            for k in range(14): t=k/14; v=p.lerp(q,t)+Vector((0,0,.03*sin(t*pi)))+Vector((r.gauss(0,.004),)*3); m.box(v,(.008,)*3,misch(hx('7A4FE0'),hx('E07AD9'),r.random()),0,(r.random(),r.random(),0),1)
def uni(m,c,rad,seed,n=700):
    r=random.Random(seed); f=[hx(x) for x in('FF9A5C','FFD9A0','6FA8FF','B07CFF','FF6FA0')]
    for i in range(n): v=Vector((r.gauss(0,1),r.gauss(0,1),r.gauss(0,1))).normalized(); t=noise.noise(v*3+Vector((seed,0,0))); m.box(Vector(c)+v*rad*(.94+.06*r.random()),(rad*.05,)*3,misch(f[(seed+int((t+1)*3))%5],WEISS,r.random()**5),0,(r.random(),r.random(),0),1)
    m.ball(c,rad*.88,hx('14102E'),sub=3)
@ding
def universum(m): uni(m,(0,0,.5),.5,1,1700)
# ---- jenseits
@ding
def schaum(m): r=random.Random(20); [uni(m,(r.gauss(0,.22),r.gauss(0,.2),.3+r.gauss(0,.1)),r.uniform(.07,.17),i,90) for i in range(16)]
@ding
def multi(m): [uni(m,(.33*cos(i*2.4)*(i/14)**.5*1.2,.33*sin(i*2.4)*(i/14)**.5*1.2,.2+.25*(i%3)),.10,i,110) for i in range(15)]
@ding
def murmel(m): m.ball((0,0,.5),.5,lambda p:misch(hx('2FA7A0'),hx('F2762E'),.5+.5*sin(p.x*3+p.z*6+noise.noise(p*2)*4)),sub=6)
@ding
def tasche(m):
    j=hx('34507A'); m.box((0,0,.45),(.3,.9,.9),j,.1); m.box((.17,0,.40),(.04,.7,.66),misch(j,WEISS,.12),.02)
    for k in(-1,1): [m.box((.195,k*.31,.1+i*.075),(.01,.012,.045),GELB,.002) for i in range(8)]
    for y in(-.3,.3): m.zyl((.2,y,.69),.03,.03,hx('D9A62B'),'X')
    uni(m,(.05,.1,.9),.12,3,200)
@ding
def schildkroete(m):
    g=hx('6FA04A'); m.ball((0,0,.22),.36,lambda p:misch(hx('8A5A34'),hx('C98F4F'),1.6*abs(noise.cell(p*3)) if p.z>0 else 0),(1.15,1,.72),5); m.ball((.52,0,.26),.13,g)
    for k in(-1,1): m.ball((.62,k*.07,.31),.025,DUNKEL,sub=2); m.ball((.28,k*.32,.08),.1,g,(1.2,.9,.8)); m.ball((-.28,k*.32,.08),.1,g,(1.2,.9,.8))
    uni(m,(0,0,.62),.17,2,260)
@ding
def schublade(m): m.box((-.1,0,.4),(.8,.9,.8),HOLZ,.03); m.box((.42,0,.30),(.5,.74,.05),hx('8C5A30'),.01); [m.box((.42,k*.36,.40),(.5,.04,.25),hx('C98F4F'),.01) for k in(-1,1)]; m.box((.68,0,.40),(.05,.80,.30),hx('C98F4F'),.02); m.ball((.73,0,.40),.04,GELB); m.box((.31,0,.68),(.04,.8,.2),hx('C98F4F'),.02); m.ball((.35,0,.68),.04,GELB); uni(m,(.45,-.12,.46),.13,4,200); uni(m,(.42,.2,.42),.08,2,120)
@ding
def pluseins(m): m.box((0,0,.4),(.8,.8,.8),DUNKEL,.05); m.box((.41,-.12,.42),(.05,.36,.09),GELB,.01,mat=1); m.box((.41,-.12,.42),(.05,.09,.36),GELB,.01,mat=1); m.box((.41,.20,.42),(.05,.08,.36),GELB,.01,mat=1)
@ding
def nochein(m): uni(m,(0,0,.5),.5,3,1700)
@ding
def nichts(m): m.ball((0,0,.5),.36,hx('030308')); m.ring((0,0,.5),.47,.02,WEISS,'X',mat=1,seg=80)
@ding
def karton(m):
    k=hx('C99A63'); m.box((0,0,.3),(.8,.8,.6),k,.01); m.box((0,0,.605),(.72,.72,.01),hx('2A1C40'),0)
    for a,(x,y) in((0,(.5,0)),(1,(-.5,0)),(2,(0,.5)),(3,(0,-.5))): m.box((x,y,.68),(.24,.78,.015) if x else (.78,.24,.015),misch(k,WEISS,.12),.003,(0,-.7 if x>0 else .7,0) if x else (.7 if y>0 else -.7,0,0))
    m.box((.402,0,.3),(.01,.12,.6),hx('E3C79A'),0); uni(m,(0,0,.72),.2,1,300)
for i,f in enumerate(D):
    m=M(); f(m); m.T=Matrix(); fertig(f'SM_D{i}',m,True)
m=M()
for i,(x,y,z,r) in enumerate(((0,0,.3,.34),(.42,.05,.24,.26),(-.42,.03,.22,.25),(.2,-.15,.42,.24),(-.18,.12,.45,.26),(.7,0,.16,.15),(-.68,0,.15,.14))): m.ball((x,y,z),r,WEISS,sub=3)
fertig('SM_Wolke',m,True)
m=M(); m.ball((0,0,0),.5,lambda p:misch(hx('8A8078'),hx('5C544E'),.5+noise.noise(p*4)),(1.2,.9,.8),4,form=lambda p:1+.35*noise.fractal(p*1.7,1,2,4)); fertig('SM_Fels',m)
m=M(); m.zyl((0,0,-.25),1,.5,WEISS,seg=96,bev=.02); m.ring((0,0,-.02),.965,.012,WEISS,mat=1,seg=96); fertig('SM_Scheibe',m)
m=M(); b=bmesh.new(); bmesh.ops.create_icosphere(b,subdivisions=5,radius=1); bmesh.ops.reverse_faces(b,faces=b.faces[:]); m.add(b,WEISS); fertig('SM_Himmel',m)
# ---------------------------------------------------------------- Ausgabe
for o in L:
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
    bpy.ops.export_scene.fbx(filepath=OUT+o.name+'.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',bake_anim=False,colors_type='SRGB')
print('FARBE',[tuple(round(x,2) for x in L[1].data.color_attributes[0].data[i].color_srgb) for i in(0,400,2000)],[a.name for a in L[1].data.color_attributes]); print('MODELLE',len(L),'Dinge',len(D),'Dreiecke',sum(len(p.vertices)-2 for o in L for p in o.data.polygons))
# Uebersicht
sc=bpy.context.scene; sc.render.engine='BLENDER_WORKBENCH'; s=sc.display.shading; s.light='STUDIO'; s.color_type='VERTEX'; s.show_cavity=True; s.show_shadows=True; sc.render.resolution_x,sc.render.resolution_y=1800,1100
cam=bpy.data.objects.new('K',bpy.data.cameras.new('K')); sc.collection.objects.link(cam); sc.camera=cam; cam.data.type='ORTHO'
def blatt(name,objs,sp,w):
    for o in L: o.hide_render=True
    for i,o in enumerate(objs): o.hide_render=False; o.location=(0,(i%sp)*w,-(i//sp)*w*1.05); o.rotation_euler=(0,0,.5)
    ze=(len(objs)-1)//sp+1; cam.data.ortho_scale=max(sp*w,ze*w*1.05*1800/1100)*1.02; cam.location=(30,(sp-1)*w/2,-(ze-1)*w*1.05/2+w*.35+8); cam.rotation_euler=(Vector((0,(sp-1)*w/2,-(ze-1)*w*1.05/2+w*.35))-cam.location).to_track_quat('-Z','Y').to_euler(); sc.render.filepath='D:/BuildTheEiffel/Modelle/'+name; bpy.ops.render.render(write_still=True)
N={o.name:o for o in L}
blatt('blatt_maschinen.png',[N[x] for i in range(12) for x in(f'SM_M{i}',f'SM_T{i}') if x in N]+[N['SM_Block'],N['SM_Fels']],6,3.9)
blatt('blatt_werke.png',[N[x] for x in('SM_W0','SM_W1','SM_V1','SM_W2','SM_V2','SM_W3','SM_V3','SM_I0','SM_I1','SM_I2','SM_I3','SM_Traeger')],4,4.2)
blatt('blatt_dinge.png',[N[f'SM_D{i}'] for i in range(len(D))]+[N['SM_Wolke']],8,1.12)

# ---- kleine Bilder fuer die Oberflaeche
BI='D:/BuildTheEiffel/Modelle/bilder/'; os.makedirs(BI,exist_ok=True); sc.render.film_transparent=True; sc.render.resolution_x=sc.render.resolution_y=160; sc.view_settings.view_transform='Standard'; sc.view_settings.exposure=1.0; s.show_shadows=False
for o in L: o.hide_render=True; o.location=(0,0,0)
def bildchen(name,teile):
    P=[]
    for o,loc,rot in teile: o.hide_render=False; o.location=loc; o.rotation_euler=(0,0,0); bpy.context.view_layer.update(); P+=[o.matrix_world@Vector(c) for c in o.bound_box]
    mi=sum(P,Vector())/len(P); d=Vector((1,-.62,.62)).normalized(); cam.location=mi+d*40; cam.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler(); bpy.context.view_layer.update(); I=cam.matrix_world.inverted(); q=[I@p for p in P]
    cx=(max(p.x for p in q)+min(p.x for p in q))/2; cy=(max(p.y for p in q)+min(p.y for p in q))/2; cam.data.ortho_scale=1.06*max(max(p.x for p in q)-min(p.x for p in q),max(p.y for p in q)-min(p.y for p in q)); cam.location=cam.matrix_world@Vector((cx,cy,0)); sc.render.filepath=BI+name; bpy.ops.render.render(write_still=True)
    for o,_,_ in teile: o.hide_render=True
for i in range(len(D)): bildchen(f'B_D{i}.png',[(N[f'SM_D{i}'],(0,0,0),0)])
for i in range(4): bildchen(f'B_I{i}.png',[(N[f'SM_I{i}'],(0,0,0),0)])
for i,t in enumerate(([('SM_W0',(0,0,0))],[('SM_W1',(0,0,0)),('SM_V1',(0,0,2.2))],[('SM_W2',(0,0,0)),('SM_V2',(0,0,1.12))],[('SM_W3',(0,0,0)),('SM_V3',(.3,0,2.5))],[('SM_M3',(0,0,0)),('SM_T3',(0,0,3.08))])): bildchen(f'B_W{i}.png',[(N[n],p,0) for n,p in t])
print('BILDER fertig')
