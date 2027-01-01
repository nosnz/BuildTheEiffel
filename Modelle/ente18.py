# 1.8: die Ente neu: Kabine und Kasten geschlossen, Raeder und Hecktueren einzeln, Radkaesten aussen. Meter, +X vorn
q=open('D:/BuildTheEiffel/Modelle/vorort.py',encoding='utf8').read(); exec(q[:q.index('# ---------------------------------------------------------------- Haus (franz')])
def haut(m,P,b,col,rund=.10):
    g=bmesh.new(); zM=max(p[1] for p in P); zm=min(p[1] for p in P); F=[]
    for s in(-1,1): F.append([g.verts.new((x,s*b/2*(1-.10*((z-zm)/(zM-zm))**2),z)) for x,z in P])
    n=len(P); g.faces.new(F[0][::-1]); g.faces.new(F[1]); [g.faces.new((F[0][i],F[0][(i+1)%n],F[1][(i+1)%n],F[1][i])) for i in range(n)]
    bmesh.ops.recalc_face_normals(g,faces=g.faces[:]); bmesh.ops.bevel(g,geom=g.edges[:],offset=rund,segments=4,profile=.5,affect='EDGES',clamp_overlap=True); m.add(g,col,0,None,50)
def loft(m,A,B,x0,x1,col): # geschlossenes Blech zwischen aeusserem und innerem Querschnitt (y,z)
    g=bmesh.new(); V=[[[g.verts.new((x,y,z)) for y,z in P] for P in(A,B)] for x in(x0,x1)]; n=len(A)
    for i in range(n-1):
        g.faces.new((V[0][0][i],V[0][0][i+1],V[1][0][i+1],V[1][0][i])); g.faces.new((V[0][1][i+1],V[0][1][i],V[1][1][i],V[1][1][i+1]))
        for k in(0,1): g.faces.new((V[k][0][i],V[k][1][i],V[k][1][i+1],V[k][0][i+1]))
    for i in(0,n-1): g.faces.new((V[0][0][i],V[1][0][i],V[1][1][i],V[0][1][i]))
    bmesh.ops.recalc_face_normals(g,faces=g.faces[:]); m.add(g,col,0,None,35)
def platte(m,P,x0,x1,col):
    g=bmesh.new(); V=[[g.verts.new((x,y,z)) for y,z in P] for x in(x0,x1)]; n=len(P); g.faces.new(V[0]); g.faces.new(V[1]); [g.faces.new((V[0][i],V[0][(i+1)%n],V[1][(i+1)%n],V[1][i])) for i in range(n)]; bmesh.ops.recalc_face_normals(g,faces=g.faces[:]); m.add(g,col,0,None,30)
def koti(m,x,z,R,y0,y1,s,col,a0=-.12,a1=pi+.12,K=18): # Radkasten: gewoelbtes Blech mit Lippe, innen an der Karosserie
    Q=[(R,y0),(R,y1-.06),(R-.02,y1-.015),(R-.07,y1)]; g=bmesh.new(); V=[]
    for i in range(K+1): a=a0+(a1-a0)*i/K; V.append([[g.verts.new((x+cos(a)*(r-t),s*(y-t*.5),z+sin(a)*(r-t))) for r,y in Q] for t in(0,.022)])
    for i in range(K):
        for j in range(3): g.faces.new((V[i][0][j],V[i+1][0][j],V[i+1][0][j+1],V[i][0][j+1])); g.faces.new((V[i][1][j+1],V[i+1][1][j+1],V[i+1][1][j],V[i][1][j]))
        for j in(0,3): g.faces.new((V[i][0][j],V[i+1][0][j],V[i+1][1][j],V[i][1][j]))
    for i in(0,K): [g.faces.new((V[i][0][j],V[i][0][j+1],V[i][1][j+1],V[i][1][j])) for j in range(3)]
    bmesh.ops.recalc_face_normals(g,faces=g.faces[:]); m.add(g,col,0,None,60)
x0,x1,wb=-1.88,-.36,.70; ZS=1.72; bogen=lambda w,h,z:[(-w,z)]+[(-cos(t)*w,ZS+sin(t)*h) for t in[pi*i/18 for i in range(19)]]+[(w,z)]
def blech(m,C,C2):
    haut(m,[(-.42,.40),(.95,.40),(.95,.98),(.62,1.05),(.36,1.52),(.05,1.62),(-.42,1.62)],1.36,C,.05); haut(m,[(.55,.40),(1.60,.40),(1.70,.60),(1.63,.86),(1.25,1.02),(.55,1.08)],1.02,C,.08)
    for i in range(7): m.box((1.02,-.30+i*.1,1.005-.012*abs(i-3)),(.80,.028,.03),C2,.01,(0,.115,0))
    loft(m,bogen(wb+.015,.22,.44),bogen(wb-.015,.19,.44),x0,x1,C); platte(m,bogen(wb+.005,.21,.44),x1-.02,x1+.02,C) # Kasten in einem Stueck, vorn zu
    loft(m,bogen(wb+.035,.24,.44),bogen(wb-.018,.187,.44),x0-.02,x0+.05,C2); loft(m,bogen(wb+.03,.235,.44),bogen(wb,.205,.44),x1-.03,x1+.03,C2)
    m.box((x0+.01,0,1.86),(.05,.9,.10),C2,.01) # Sturz ueber den Tueren
    platte(m,[(-wb+.01,1.80)]+[(-cos(t)*(wb-.02),ZS+sin(t)*.19) for t in[.45+(pi-.9)*i/14 for i in range(15)]]+[(wb-.01,1.80)],x0-.005,x0+.03,C)
    for s in(-1,1):
        for i in range(13):
            x=x0+.12+i*(x1-x0-.24)/12; lo=.52 if abs(x+1.22)>.40 else .70; m.zyl((x,s*(wb+.016),(lo+1.70)/2),.022,1.70-lo,C,seg=8,bev=0)
        koti(m,1.24,.29,.375,.44,.84,s,C2); koti(m,-1.22,.29,.375,.69,.90,s,C)
        m.box((.27,s*.675,.72),(.78,.025,.62),C,.012); [m.box((.27,s*.690,.72+i*.09),(.68,.012,.018),C2,.004) for i in(-2,-1,0,1)]
def rest(m):
    m.box((-.13,0,.35),(3.46,.88,.12),EISEN,.03); m.box(((x0+x1)/2,0,.455),(x1-x0,1.41,.05),HOLZ,.006); [brett_ for brett_ in(m.box((x0+.10+i*.147,0,.484),(.135,1.36,.012),misch(HOLZ,DUNKEL,.12*(i%3)),.003) for i in range(10))]
    [m.stab((x,-.78,.29),(x,.78,.29),.032,EISEN) for x in(1.24,-1.22)]
    for s in(-1,1):
        m.stab((1.40,s*.40,.94),(1.40,s*.56,1.06),.026,EISEN); m.ball((1.40,s*.56,1.08),.12,CHROM,(1.15,1,1),3); m.zyl((1.49,s*.56,1.08),.10,.05,hx('FFF3C8'),'X',seg=22,mat=1); m.ring((1.51,s*.56,1.08),.103,.013,CHROM,'X',seg=24)
        m.box((.13,s*.645,1.26),(.50,.03,.33),GLAS,.02); m.box((.13,s*.660,1.26),(.025,.02,.33),DUNKEL,.004); m.ring if False else None; m.box((.02,s*.700,.92),(.13,.02,.03),CHROM,.006)
        m.stab((.60,s*.60,1.10),(.72,s*.78,1.18),.013,CHROM,6); m.ball((.72,s*.80,1.19),.062,CHROM,(.4,1,1),2)
        m.box((x0-.025,s*.655,.58),(.03,.07,.15),hx('D8322A'),.01); m.box((-1.12,s*(wb+.045),1.38),(.86,.012,.34),CREME,.004); m.stab((1.78,s*.34,.34),(1.78,s*.34,.56),.03,CHROM); m.box((x0-.06,s*.44,.36),(.09,.4,.05),CHROM,.012)
        m.box((.27,s*.60,.385),(1.0,.18,.05),DUNKEL,.015)
    m.box((1.665,0,.70),(.06,.62,.30),CHROM,.02); [m.box((1.70,0,.58+i*.05),(.02,.56,.018),EISEN,.004) for i in range(6)]; m.box((1.71,0,.78),(.02,.16,.05),CHROM,.005)
    m.box((.505,0,1.30),(.03,1.04,.40),GLAS,.01,(0,-.52,0)); [m.box((.55,s*.05,1.18),(.02,.36,.015),GUMMI,.003,(0,0,s*.35)) for s in(-1,1)]
    m.stab((1.78,-.60,.42),(1.78,.60,.42),.035,CHROM); m.box((1.73,0,.42),(.10,.6,.06),EISEN,.01); m.box((1.815,0,.50),(.02,.40,.09),hx('F3D34A'),.004); m.stab((x0,0,.40),(x0-.10,0,.42),.03,EISEN)
W1,W2=hx('F0F0F0'),hx('C4C4C4')
m=M(); blech(m,W1,W2); fertig('SM_G_VBlech',m); m=M(); rest(m); fertig('SM_G_VRest',m); m=M(); blech(m,ENTE,ENTE2); rest(m); fertig('SM_G_VEnte',m)
def tuer(m,C,C2): m.box((-.014,.348,1.145),(.028,.690,1.30),C,.008); m.box((-.032,.348,.80),(.012,.56,.46),C2,.01); m.box((-.032,.348,1.40),(.012,.46,.44),C2,.01)
def tuer_rahmen(m): m.box((-.022,.348,1.40),(.044,.38,.36),GLAS,.012); m.box((-.045,.63,1.02),(.03,.03,.16),CHROM,.008); [m.zyl((-.02,.0,z),.022,.12,EISEN,seg=10) for z in(.65,1.6)]
def spiegel_tuer(m):
    # Bake the Y reflection into the mesh and restore outward winding. UE instances then all have positive determinant.
    m.bm.transform(Matrix.Diagonal((1,-1,1,1))); bmesh.ops.reverse_faces(m.bm,faces=m.bm.faces[:]); m.bm.normal_update()
for sf in ('','L'):
    m=M(); tuer(m,W1,W2)
    if sf: spiegel_tuer(m)
    fertig('SM_G_VTuerB'+sf,m)
    m=M(); tuer_rahmen(m)
    if sf: spiegel_tuer(m)
    fertig('SM_G_VTuerR'+sf,m)
m=M() # ein Rad, Nabe im Ursprung, aussen ist +Y
m.ring((0,0,0),.235,.055,GUMMI,'Y',flach=1.1,seg=40); [m.box((cos(a)*.283,0,sin(a)*.283),(.018,.10,.022),DUNKEL,.003,(0,-a,0)) for a in[i*pi/18 for i in range(36)]]; m.zyl((0,.005,0),.19,.075,CREME,'Y',seg=30); m.ring((0,.042,0),.165,.012,hx('C8352C'),'Y',seg=30)
m.zyl((0,.050,0),.070,.045,CHROM,'Y',seg=18); [m.zyl((cos(a)*.115,.045,sin(a)*.115),.024,.02,DUNKEL,'Y',seg=12,bev=0) for a in[i*pi/3 for i in range(6)]]; m.stab((-.02,.075,0),(.05,.075,0),.010,hx('C8352C')); fertig('SM_G_VRad',m)
m=M() # Anhaenger, Kupplung im Ursprung
m.stab((0,0,.42),(-.75,0,.42),.04,EISEN); m.stab((-.1,0,.42),(-.8,.5,.42),.025,EISEN); m.stab((-.1,0,.42),(-.8,-.5,.42),.025,EISEN); m.ball((0,0,.44),.07,CHROM,sub=2); m.box((-1.7,0,.50),(1.95,1.38,.08),HOLZ,.006); m.box((-1.7,0,.42),(1.9,.7,.09),EISEN,.02)
for s in(-1,1):
    m.box((-1.7,s*.665,.77),(1.95,.02,.50),HOLZ2,.004); [m.box((-1.7,s*.685,.60+i*.165),(1.95,.035,.158),misch(HOLZ,DUNKEL,.05*i),.008) for i in range(3)]; [m.box((x,s*.712,.75),(.07,.03,.56),EISEN,.006) for x in(-.76,-1.7,-2.64)]
    koti(m,-1.7,.29,.36,.69,.92,s,EISEN2); m.box((-2.70,s*.55,.60),(.03,.10,.12),hx('D8322A'),.01)
for x in(-.735,-2.665): m.box((x,0,.77),(.02,1.34,.50),HOLZ2,.004); [m.box((x+(.02 if x>-1 else -.02),0,.60+i*.165),(.03,1.38,.158),misch(HOLZ,DUNKEL,.05*i),.008) for i in range(3)]
m.stab((-1.7,-.82,.29),(-1.7,.82,.29),.032,EISEN); fertig('SM_G_VHaenger',m)
q0=open('D:/BuildTheEiffel/Modelle/modelle.py',encoding='utf8').read(); i=q0.index('# ---------------------------------------------------------------- Ausgabe'); j=q0.index("print('FARBE'"); exec(q0[i:j]); print('GERAETE',{o.name:sum(len(p.vertices)-2 for p in o.data.polygons) for o in L})
k=q0.index('# Uebersicht'); e=q0.index("blatt('blatt_maschinen.png'"); exec(q0[k:e]); s.show_shadows=False; sc.view_settings.exposure=1; N={o.name:o for o in L}
q=open('D:/BuildTheEiffel/Modelle/vorort.py',encoding='utf8').read(); q=q[q.index('for o in sc.objects:\n'):]; q=q[:q.index("ansicht('blatt_ente.png'")]; exec(q)
def ganz(x,y,g,auf=0,st=0,h=False):
    T=Matrix.Translation((x,y,0))@Matrix.Rotation(g,4,'Z'); r=[('G_VEnte',(x,y,0),(0,0,g))]
    for a,sx,yy in((1.24,1,.74),(1.24,-1,.74),(-1.22,1,.80),(-1.22,-1,.80)): p=T@Vector((a,sx*yy,.29)); r.append(('G_VRad',p,(0,0,g+(0 if sx>0 else pi)+(st if a>0 else 0))))
    for sx in(1,-1):
        p=T@Vector((x0-.005,sx*.70,0))
        for n in('G_VTuerB','G_VTuerR'): r.append((n+('L' if sx>0 else ''),p,(0,0,g+(auf if sx>0 else -auf))))
    if h: r.append(('G_VHaenger',T@Vector((-1.95,0,0)),(0,0,g))); r+=[('G_VRad',T@Vector((-3.65,sx*.82,.29)),(0,0,g+(0 if sx>0 else pi))) for sx in(1,-1)]
    return r
def cp(n,p,r=(0,0,0),f=1): o=bpy.data.objects.new('k',N['SM_'+n].data); sc.collection.objects.link(o); o.location=p; o.rotation_euler=r; o.scale=(f,f,f) if not isinstance(f,tuple) else f; return o
ansicht('blatt_ente.png',ganz(0,0,0,0,.4)+ganz(0,-4,pi,1.5)+ganz(-4,1,pi/2,0,0,True),(.7,-1,.55)); ansicht('blatt_ente2.png',ganz(0,0,pi,1.5)+ganz(0,-3,pi,0),(1,-.35,.30))
sc.render.resolution_x=sc.render.resolution_y=256; sc.render.film_transparent=True; ansicht('bilder/B_G7.png',ganz(0,0,0),(.8,-1,.55)); ansicht('bilder/B_G9.png',ganz(0,0,0,0,0,True),(.8,-1,.55)); print('FERTIG')
