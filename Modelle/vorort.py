# Der Vorort mit der Mine im Vorgarten: Haus, Strasse, Zaun, Ente mit Kasten. Meter; Garten x -14..8, y -11..11, Haus dahinter bei x -20
q=open('D:/BuildTheEiffel/Modelle/fein.py',encoding='utf8').read(); exec(q[:q.index('# ---------------------------------------------------------------- Hochofen')])
random.seed(23); Pz,Pz2,ZIE,ZIE2,LADEN,SOCK,GLAS,RAHM,ENTE,ENTE2,CHROM,PAPP=[hx(x) for x in 'E8D9B8 D9C49A B5553A 94402C 4F7F8C 9A8F80 5B7F94 F1EDE2 8FA9A6 6F8C8A C9CDD2 B98F5C'.split()]
# ---------------------------------------------------------------- Haus (franzoesisches Landhaus), Tuer nach +X, 9 x 11 m
def fenster(m,x,y,z,b=1.0,h=1.45,la=LADEN,kasten=True):
    m.box((x+.02,y,z),(.10,b+.22,h+.22),RAHM,.02); m.box((x+.05,y,z),(.10,b,h),GLAS,.01); m.box((x+.105,y,z),(.04,.06,h),RAHM,.008); [m.box((x+.105,y,z+t*h),(.04,b,.045),RAHM,.008) for t in(-.17,.17)]; m.box((x+.10,y,z-h/2-.13),(.26,b+.4,.10),SOCK,.02); m.box((x+.06,y,z+h/2+.17),(.13,b+.36,.18),SOCK,.02)
    for s in(-1,1): # Klapplaeden
        m.box((x+.09,y+s*(b*.77+.06),z),(.06,b*.52,h+.06),la,.012); [m.box((x+.125,y+s*(b*.77+.06),z-h*.42+i*h*.84/11),(.03,b*.42,.05),misch(la,WEISS,.12),0,(0,.4,0)) for i in range(12)]
    if kasten:
        m.box((x+.32,y,z-h/2+.02),(.26,b+.1,.2),hx('8A4A2F'),.02)
        for i in range(16): a=y+rnd(-b/2,b/2); m.ball((x+.32+rnd(-.09,.12),a,z-h/2+rnd(.13,.24)),rnd(.06,.1),hx('4E8A3A'),sub=1); m.ball((x+.34+rnd(-.09,.14),a+rnd(-.05,.05),z-h/2+rnd(.2,.32)),rnd(.035,.06),random.choice([hx('E0384C'),hx('F2F0E8'),hx('E86FA0')]),sub=1)
def dach(m,l,b,z,h,col=ZIE,ueber=.45):
    n=Vector((0,0,1)); w=math.atan2(h,b/2+0); L_=math.hypot(h,b/2)+ueber
    for s in(-1,1):
        k=int(L_/.33)
        for i in range(k):
            t=(i+.5)*L_/k; c=Vector((s*(b/2+ueber*cos(w)-t*cos(w)),0,z-ueber*sin(w)+t*sin(w)))
            a=int(l/.62)
            for j in range(a): m.box(c+Vector((0,-l/2+(j+.5)*l/a+(.12 if i%2 else -.12),.03)),(L_/k*1.35,l/a*.97,.06),misch(col,ZIE2,random.random()*.8),.012,(0,s*(w+.07),0))
    m.zyl((0,0,z+h+.06),.12,l+.3,ZIE2,'Y',seg=12)
def haus(n,wand,la,gross=True):
    m=M(); B,T,H=11.,8.4,5.6; m.box((0,0,H/2),(T,B,H),wand,.04); m.box((0,0,.3),(T+.14,B+.14,.7),SOCK,.03); m.box((0,0,2.95),(T+.10,B+.10,.14),SOCK,.02)
    for s in(-1,1):
        for t in(-1,1):
            for i in range(9): m.box((s*T/2,t*B/2,.85+i*.55),(.5 if i%2 else .34,.34 if i%2 else .5,.5),misch(SOCK,Pz,.45+random.random()*.3),.03)
    for z in(5.62,): m.box((0,0,z),(T+.5,B+.5,.16),RAHM,.03)
    g=bmesh.new(); vs=[g.verts.new(v) for v in((-T/2,-B/2,H),(T/2,-B/2,H),(0,-B/2,H+3.2),(-T/2,B/2,H),(T/2,B/2,H),(0,B/2,H+3.2))]; [g.faces.new([vs[i] for i in f]) for f in((0,1,2),(3,5,4),(0,3,4,1),(1,4,5,2),(0,2,5,3))]; m.add(g,wand)
    dach(m,B+.8,T,H+.02,3.2); X=T/2
    for y in(-3.7,3.7): fenster(m,X,y,1.75,1.15,1.5,la); fenster(m,X,y,4.25,1.05,1.45,la)
    fenster(m,X,0,4.25,1.05,1.45,la)
    m.box((X+.03,0,1.35),(.14,1.45,2.55),RAHM,.03); m.box((X+.09,0,1.3),(.10,1.1,2.25),hx('7A2F26'),.02); [m.box((X+.15,s*.26,z),(.03,.36,h),hx('8E3B30'),.015) for s in(-1,1) for z,h in((.75,.8),(1.75,.75))]; m.box((X+.15,0,2.28),(.03,.9,.22),GLAS,.01); m.ball((X+.18,.42,1.25),.05,MESS,sub=2) # Tuer
    for i in range(3): m.box((X+.55+i*.32,0,.32-i*.13),(.9-.0*i,2.0+.3*i,.26),SOCK,.03)
    m.box((X+.6,0,2.95),(1.3,2.1,.08),ZIE,.02,(0,.22,0)); [m.stab((X+.08,s*.9,2.35),(X+.95,s*.9,2.78),.035,EISEN) for s in(-1,1)]; m.ball((X+.25,.95,2.15),.10,LICHT,mat=1,sub=2); m.box((X+.12,.95,2.2),(.14,.06,.06),EISEN,.01)
    m.box((-1.2,2.6,H+3.1),(.9,.7,2.2),hx('A8492F'),.03); m.box((-1.2,2.6,H+4.2),(1.05,.85,.14),SOCK,.02); [m.zyl((-1.2,2.6+s*.18,H+4.45),.13,.4,ZIE,seg=12) for s in(-1,1)] # Schornstein
    for y in(-2.2,2.2): # Gauben
        m.box((2.05,y,H+1.55),(1.9,1.3,1.3),wand,.03); fenster(m,3.0,y,H+1.55,.72,.85,la,False); [m.box((2.1,y+s*.43,H+2.42),(2.3,1.08,.07),ZIE,.02,(s*-.55,0,0)) for s in(-1,1)]
    m.stab((X+.12,B/2-.12,.1),(X+.12,B/2-.12,5.5),.05,hx('7E8B8F'),10); m.zyl((X+.28,0,5.55),.08,B+.8,hx('7E8B8F'),'Y',seg=12)
    for i in range(70): a=random.random(); z=a*4.6; m.ball((X+rnd(.02,.12),-B/2+.45+rnd(-.5,.45)*(1-a*.6),z+.2),rnd(.12,.25),misch(hx('3F7A35'),hx('78A848'),random.random()),(.5,1,1),1) # Efeu
    fertig(n,m)
haus('SM_G_VHaus0',Pz,LADEN); haus('SM_G_VHaus1',hx('E3B9A0'),hx('5B7F4E')); haus('SM_G_VHaus2',hx('EDEAE0'),hx('8A3B30'))
# ---------------------------------------------------------------- Zaun 2 m, Pfosten, Tor, Kleinkram
m=M(); [m.box((0,-.9+i*.2,.52),(.03,.11,.86+.05*sin(i*2.1)),misch(WEISS,CREME,random.random()*.5),.012) for i in range(10)]; [m.box((-.035,0,z),(.04,2.0,.08),CREME,.01) for z in(.3,.76)]; m.box((-.02,-1,.55),(.11,.11,1.1),CREME,.02); m.ball((-.02,-1,1.14),.075,CREME,sub=2); fertig('SM_G_VZaun',m)
m=M(); m.zyl((0,0,2.1),.055,4.2,hx('2F4A3C'),seg=12); m.dreh([(.0,0),(.2,0),(.17,.12),(.09,.3),(.07,.7),(0,.7)],hx('2F4A3C'),14); m.stab((0,0,4.1),(.55,0,4.45),.035,hx('2F4A3C')); m.dreh([(0,.22),(.08,.2),(.3,0),(.26,0),(0,.12)],hx('2F4A3C'),18,c=(.6,0,4.3)); m.ball((.6,0,4.31),.11,LICHT,mat=1,sub=2); fertig('SM_G_VLampe',m)
m=M(); # Gartenkram: Briefkasten, Zwerg, Schubkarre, Giesskanne, Bank
m.box((0,0,.55),(.10,.10,1.1),HOLZ2,.015); m.box((0,0,1.22),(.42,.30,.32),hx('D9A72E'),.05); m.box((.215,0,1.28),(.02,.2,.04),GUMMI,.004); m.box((.0,.16,1.32),(.03,.02,.2),LACKR,.004); fertig('SM_G_VPost',m)
m=M(); m.zyl((0,0,.04),.16,.08,hx('6B8A4A'),seg=16); m.dreh([(0,.06),(.13,.06),(.16,.2),(.11,.38),(0,.4)],hx('3568A8'),18); m.ball((0,0,.46),.105,HAUT,sub=2); m.dreh([(.12,.5),(.10,.6),(.0,.86)],LACKR,16); m.ball((.07,0,.37),.10,WEISS,(.7,.9,1.25),2); m.ball((.105,0,.47),.032,hx('E5967C'),sub=1); [m.ball((.09,s*.045,.505),.014,DUNKEL,sub=1) for s in(-1,1)]; [m.ball((.08,s*.07,.05),.06,HOLZ2,(1.5,.9,.8),1) for s in(-1,1)]; [m.stab((0,s*.12,.33),(.1,s*.15,.2),.035,hx('3568A8'),8) for s in(-1,1)]; m.stab((.13,.16,.02),(.13,.16,.5),.012,HOLZ,6); m.box((.13,.16,.54),(.02,.09,.12),EISEN2,.004); fertig('SM_G_VZwerg',m)
m=M(); m.dreh([(0,.0)],DUNKEL) if False else None; m.zyl((.62,0,.2),.2,.09,GUMMI,'Y',seg=22); m.zyl((.62,0,.2),.11,.1,LACKR,'Y',seg=16); b=bmesh.new(); bmesh.ops.create_cube(b,size=1)
for v in b.verts: v.co=Vector((v.co.x*(.98 if v.co.z>0 else .55),v.co.y*(.66 if v.co.z>0 else .42),v.co.z*.3))
m.add(b,LACKT,0,Matrix.Translation((.1,0,.53))); m.box((.1,0,.67),(.92,.6,.03),hx('5A3E2B'),.0); [fels(m,(.1+rnd(-.3,.3),rnd(-.18,.18),.71),rnd(.08,.14),ROST if i%2 else GUMMI,sub=1) for i in range(9)]
for s in(-1,1): m.stab((.62,s*.08,.2),(-.85,s*.29,.58),.024,HOLZ,8); m.stab((-.2,s*.2,.42),(-.28,s*.22,.0),.018,EISEN,8)
fertig('SM_G_VKarre',m)
m=M(); [m.stab((0,s*2,0),(0,s*2,1.9),.04,EISEN) for s in(-1,1)]; [m.stab((-.4,s*2,1.85),(.4,s*2,1.85),.03,EISEN) for s in(-1,1)]
for x in(-.3,.3): m.stab((x,-2,1.86),(x,2,1.80),.007,WEISS,4)
for i,(y,b,h,c) in enumerate(((-1.4,.7,.9,'F1EDE2'),(-.5,.55,.6,'C8473C'),(.35,.7,.75,'3568A8'),(1.2,.6,.95,'E8C04A'))):
    g=bmesh.new(); bmesh.ops.create_grid(g,x_segments=8,y_segments=6,size=.5)
    for v in g.verts: y_,z_=v.co.x,v.co.y; v.co=Vector(((.3 if i%2 else -.3)+.035*sin(y_*9+i)*(0.5-z_),y+y_*b,1.82+(z_-.5)*h))
    bmesh.ops.solidify(g,geom=g.faces[:],thickness=.012); m.add(g,hx(c))
fertig('SM_G_VWaesche',m)
m=M(); W=hx('7D5A3C'); [m.box((x,0,.95),(.03,1.7,1.9),W,.01) for x in(-1.1,1.1)]; [m.box((-1.0+i*.2,s*.85,.98),(.19,.03,1.96),misch(W,HOLZ,random.random()),.008) for i in range(11) for s in(-1,1)]; [m.box((s*.6,0,2.15),(1.35,2.0,.05),hx('4A4E54'),.01,(0,s*.42,0)) for s in(-1,1)]; m.box((1.12,0,.9),(.04,.8,1.7),hx('5B7F4E'),.01); m.box((1.15,.28,.9),(.03,.05,.1),EISEN,.005); [m.stab((1.16,.6+.12*i,.05),(1.12,.6+.1*i,1.5),.018,HOLZ,6) for i in range(2)]; fertig('SM_G_VSchuppen',m)
# ---------------------------------------------------------------- Ente mit Kastenaufbau, faehrt nach +X, Klappe hinten offen
m=M()
def haut(P,b,col,rund=.10,seg=0): # Seitenprofil (x,z) zu Blechkoerper der Breite b, oben schmaler
    g=bmesh.new(); zM=max(p[1] for p in P); zm=min(p[1] for p in P); F=[]
    for s in(-1,1): F.append([g.verts.new((x,s*b/2*(1-.10*((z-zm)/(zM-zm))**2),z)) for x,z in P])
    n=len(P); g.faces.new(F[0][::-1]); g.faces.new(F[1]); [g.faces.new((F[0][i],F[0][(i+1)%n],F[1][(i+1)%n],F[1][i])) for i in range(n)]
    bmesh.ops.recalc_face_normals(g,faces=g.faces[:]); bmesh.ops.bevel(g,geom=g.edges[:],offset=rund,segments=4,profile=.5,affect='EDGES',clamp_overlap=True); m.add(g,col,0,None,50)
haut([(-.35,.42),(.95,.42),(.95,.98),(.62,1.05),(.36,1.52),(.05,1.62),(-.35,1.62)],1.30,ENTE,.05) # Kabine
haut([(.55,.46),(1.62,.46),(1.70,.62),(1.62,.86),(1.25,1.02),(.55,1.06)],.98,ENTE,.09) # Haube
for i in range(7): m.box((1.05,-.30+i*.1,.955-.012*abs(i-3)),(.95,.028,.03),ENTE2,.01,(0,.16,0)) # Sicken
m.box((1.655,0,.72),(.05,.60,.30),CHROM,.02); [m.box((1.685,0,.60+i*.05),(.02,.54,.018),EISEN,.004) for i in range(6)]; m.box((1.70,0,.80),(.02,.16,.05),CHROM,.005) # Grill
for s in(-1,1): # Kotfluegel, Scheinwerfer, Raeder, Tueren
    for x,R_ in((1.18,.37),(-1.22,.33)):
        g=bmesh.new(); K=12; vs=[]
        for i in range(K+1):
            a=pi*(i/K); c,z=cos(a),sin(a); vs.append([g.verts.new((x+c*R_*1.15,y,.33+z*R_*1.12)) for y in(s*.46,s*.60,s*.70,s*.735)])
        for i in range(K):
            for j in range(3): g.faces.new((vs[i][j],vs[i+1][j],vs[i+1][j+1],vs[i][j+1]))
        bmesh.ops.solidify(g,geom=g.faces[:],thickness=.02); bmesh.ops.recalc_face_normals(g,faces=g.faces[:]); m.add(g,ENTE2 if x>0 else ENTE,0,None,60)
        m.ring((x,s*.63,.29),.235,.055,GUMMI,'Y',flach=1.1,seg=30); m.zyl((x,s*.63,.29),.19,.08,CREME,'Y',seg=22); m.zyl((x,s*.685,.29),.075,.04,CHROM,'Y',seg=16); [m.zyl((x+cos(a)*.115,s*.675,.29+sin(a)*.115),.013,.03,EISEN,'Y',seg=6,bev=0) for a in(.5,2.6,4.7)]
    m.stab((1.42,s*.30,.88),(1.42,s*.52,1.0),.022,EISEN); m.dreh([(0,-.13),(.06,-.12),(.115,-.02),(.12,.03),(.10,.045)],CHROM,20,c=(0,0,0)) if False else None
    m.ball((1.42,s*.54,1.02),.125,CHROM,(1.15,1,1),3); m.zyl((1.51,s*.54,1.02),.105,.05,hx('FFF3C8'),'X',seg=22,mat=1); m.ring((1.53,s*.54,1.02),.108,.013,CHROM,'X',seg=24)
    m.box((.28,s*.640,.80),(.74,.03,.62),ENTE,.02); m.box((.22,s*.615,1.28),(.56,.04,.32),GLAS,.02); m.box((.22,s*.63,1.28),(.025,.03,.33),ENTE2,.004); m.box((.02,s*.665,.92),(.13,.02,.03),CHROM,.006); [m.box((.28,s*.658,.80+i*.09),(.66,.012,.018),ENTE2,.004) for i in(-2,-1,0,1)]
    m.stab((.62,s*.62,1.12),(.72,s*.76,1.16),.012,CHROM,6); m.ball((.72,s*.78,1.17),.06,CHROM,(.4,1,1),2)
m.box((.515,0,1.30),(.025,1.0,.36),GLAS,.01,(0,-.52,0)); [m.box((.56,s*.05,1.18),(.02,.36,.015),GUMMI,.003,(0,0,s*.35)) for s in(-1,1)]; m.stab((1.76,-.56,.44),(1.76,.56,.44),.035,CHROM); [m.stab((1.78,s*.34,.40),(1.78,s*.34,.58),.03,CHROM) for s in(-1,1)]; m.box((1.755,0,.50),(.02,.40,.09),hx('F3D34A'),.004)
# Kasten aus Wellblech, hinten offen
x0,x1,bz,hz,wb=-1.88,-.36,.46,1.86,.70; m.box(((x0+x1)/2,0,bz),(x1-x0,1.40,.06),HOLZ,.01); m.box((x1,0,1.17),(.04,1.40,1.42),ENTE,.01)
for s in(-1,1):
    m.box(((x0+x1)/2,s*wb,1.17),(x1-x0,.025,1.42),ENTE,.008)
    for i in range(13):
        x=x0+.07+i*(x1-x0-.14)/12
        if abs(x+1.22)<.42: m.zyl((x,s*(wb+.012),1.33),.028,1.02,ENTE,seg=8,bev=0)
        else: m.zyl((x,s*(wb+.012),1.17),.028,1.34,ENTE,seg=8,bev=0)
for i in range(11): a=-pi/2+.12+i*(pi-.24)/10; m.box(((x0+x1)/2,sin(a)*wb*1.0,1.86+cos(a)*.17),(x1-x0,.25,.03),ENTE,.006,(-a*.32,0,0)) # Dachrundung
m.box((x0,0,1.90),(.06,1.42,.10),ENTE2,.02); [m.box((x0,s*wb,1.17),(.06,.06,1.44),ENTE2,.015) for s in(-1,1)]; [m.box((x0-.36,s*(wb+.06),1.17),(.70,.03,1.34),ENTE,.015) for s in(-1,1)]; [m.box((x0-.36,s*(wb+.08),1.50),(.36,.02,.34),GLAS,.02) for s in(-1,1)]; m.box((x0-.18,0,.40),(.42,1.30,.045),ENTE2,.015); reihe(m,(x0-.36,-.6,.43),(x0-.36,.6,.43),6,.014)
for s in(-1,1): m.box((x0-.02,s*.62,.60),(.03,.09,.16),hx('D8322A'),.01,mat=0); m.box(((x0+x1)/2,s*(wb+.045),1.40),(.86,.012,.34),CREME,.02)
[m.box((x0-.06,s*.44,.36),(.05,.4,.05),CHROM,.012) for s in(-1,1)]
m.stab((-.3,-.45,1.66),(-.3,.45,1.66),.02,EISEN); m.stab((-.32,-.28,1.74),(-.30+.62,-.28,1.70),.018,HOLZ) if False else None
fertig('SM_G_VEnte',m)
# ---------------------------------------------------------------- Boden: Rasen, Beet als Loch, Weg, Gehsteig, Strasse. Eigener Stoff Grund
RAS,WEG,STR,GEH,KIES=[hx(x) for x in '6FA64E C9BBA0 55585C B8B2A6 D8C49C'.split()]
MS.append(bpy.data.materials.new('Grund')); MS_ALT=MS[:]
def flaeche(b,x0,x1,y0,y1,z,c):
    nx,ny=max(1,round((x1-x0)/4)),max(1,round((y1-y0)/4)); V=[[b.verts.new((x0+(x1-x0)*i/nx,y0+(y1-y0)*j/ny,z)) for j in range(ny+1)] for i in range(nx+1)]; l_=b.loops.layers.color[0]
    for i in range(nx):
        for j in range(ny):
            f=b.faces.new((V[i][j],V[i+1][j],V[i+1][j+1],V[i][j+1]))
            for l in f.loops: l[l_]=c
def kante(b,x,y0,y1,z0,z1,c,r=1):
    l_=b.loops.layers.color[0]; f=b.faces.new([b.verts.new(v) for v in((x,y0,z0),(x,y1,z0),(x,y1,z1),(x,y0,z1))])
    for l in f.loops: l[l_]=c
b=bmesh.new(); b.loops.layers.color.new('Col'); G=400
flaeche(b,-G,-14,-G,G,0,RAS); flaeche(b,-14,8,11,G,0,RAS); flaeche(b,-14,8,-G,-11,0,RAS); flaeche(b,8,9.4,-G,G,0,RAS); flaeche(b,9.4,14,-G,G,.02,KIES); flaeche(b,14,16,-G,G,.14,GEH); flaeche(b,16,23,-G,G,0,STR); flaeche(b,23,25,-G,G,.14,GEH); flaeche(b,25,G,-G,G,0,RAS)
flaeche(b,-15.4,-14,-1.1,1.1,.012,GEH); [flaeche(b,19.4,19.6,-200+i*6,-197+i*6,.012,hx('F4F1EA')) for i in range(67)]
kante(b,14,-G,G,0,.14,GEH); kante(b,16,-G,G,0,.14,GEH); kante(b,23,-G,G,0,.14,GEH); kante(b,25,-G,G,0,.14,GEH); bmesh.ops.recalc_face_normals(b,faces=b.faces[:])
for f in b.faces:
    if f.normal.z<-.5: f.normal_flip()
    f.material_index=2
me=bpy.data.meshes.new('SM_G_VBoden'); b.to_mesh(me); b.free(); me.color_attributes.active_color_index=0; me.color_attributes.render_color_index=0; me.materials.append(MS[2])
for p in me.polygons: p.material_index=0
me.uv_layers.new(name='UV'); o=bpy.data.objects.new('SM_G_VBoden',me); bpy.context.scene.collection.objects.link(o); L.append(o)
# Hecke: 2 m, Laubstoff
m=M(); m.box((0,0,.8),(.8,2.05,1.55),lambda p:misch(hx('3F7530'),hx('74A548'),.5+p.z*.35+rnd(-.2,.2)),.12)
for i in range(60): m.ball((rnd(-.38,.38),rnd(-.98,.98),rnd(.2,1.6)),rnd(.14,.24),misch(hx('3F7530'),hx('82B254'),random.random()),sub=1)
fertig('SM_P_BaumHecke',m)
q0=open('D:/BuildTheEiffel/Modelle/modelle.py',encoding='utf8').read(); i=q0.index('# ---------------------------------------------------------------- Ausgabe'); j=q0.index("print('FARBE'"); exec(q0[i:j]); print('GERAETE',{o.name:sum(len(p.vertices)-2 for p in o.data.polygons) for o in L})
k=q0.index('# Uebersicht'); e=q0.index("blatt('blatt_maschinen.png'"); exec(q0[k:e]); s.show_shadows=False; sc.view_settings.exposure=1; N={o.name:o for o in L}
for o in sc.objects:
    if o.type=='MESH': o.hide_render=True; o.location=(0,0,0); o.rotation_euler=(0,0,0)
def cp(n,p,r=(0,0,0),f=1): o=bpy.data.objects.new('k',N['SM_'+n].data); sc.collection.objects.link(o); o.location=p; o.rotation_euler=r; o.scale=(f,f,f); return o
sc.render.resolution_x,sc.render.resolution_y=1500,900
def ansicht(datei,T,d):
    K=[cp(*t) for t in T]; bpy.context.view_layer.update(); P=[o.matrix_world@Vector(c) for o in K for c in o.bound_box]; mi=(Vector([min(p[i] for p in P) for i in range(3)])+Vector([max(p[i] for p in P) for i in range(3)]))/2; g=max((a-mi).length for a in P)*2
    d=Vector(d).normalized(); cam.location=mi+d*80; cam.data.clip_end=300; cam.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler(); cam.data.ortho_scale=g; sc.render.filepath='D:/BuildTheEiffel/Modelle/'+datei; bpy.ops.render.render(write_still=True); [bpy.data.objects.remove(o) for o in K]
ansicht('blatt_ente.png',[('G_VEnte',(0,0,0)),('G_VEnte',(0,-3.2,0),(0,0,pi))],(.9,-1,.5)); ansicht('blatt_vorort.png',[('G_VHaus0',(0,0,0)),('G_VZaun',(7,-2,0)),('G_VZaun',(7,0,0)),('G_VLampe',(8,4,0)),('G_VPost',(7,2.5,0)),('G_VZwerg',(6,-4,0),(0,0,0),2),('G_VKarre',(7,5.5,0)),('G_VWaesche',(5,9,0)),('G_VSchuppen',(3,-9,0)),('P_BaumHecke',(7,-5,0))],(1,-.6,.45))
sc.render.resolution_x=sc.render.resolution_y=256; ansicht('bilder/B_G7.png',[('G_VEnte',(0,0,0))],(.8,-1,.55))
print('FERTIG')
