# 1.14: real rounded removable side and rear doors, curved cabin shell, wider wheel housings.
ROOT='D:/BuildTheEiffel/'
base=open(ROOT+'Modelle/ente18.py',encoding='utf8').read();exec(base[:base.index('def blech(')])
WHITE=hx('F0F0F0'); DARK=hx('C4C4C4')
# Longitudinal side silhouette and aperture, corresponding points clockwise.
SIDE=[(-.39,.42),(.76,.42),(.85,.50),(.83,.88),(.69,1.02),(.51,1.35),(.39,1.51),(.24,1.60),(.05,1.64),(-.28,1.64),(-.39,1.56),(-.41,.56)]
DOOR=[(-.345,.47),(.685,.47),(.743,.54),(.735,.855),(.626,.991),(.455,1.315),(.349,1.461),(.213,1.54),(.035,1.585),(-.249,1.585),(-.337,1.515),(-.355,.59)]
WIN=[(-.273,1.00),(.46,1.00),(.502,1.035),(.505,1.095),(.454,1.204),(.364,1.365),(.286,1.453),(.169,1.505),(.014,1.525),(-.209,1.525),(-.269,1.474),(-.280,1.072)]
REAR=[(.025,.485),(.655,.485),(.678,.52),(.678,1.55),(.677,1.825),(.644,1.875),(.535,1.899),(.401,1.885),(.269,1.849),(.135,1.793),(.047,1.742),(.025,1.670)]
RWIN=[(.108,1.17),(.580,1.17),(.612,1.20),(.612,1.56),(.61,1.70),(.58,1.75),(.515,1.77),(.405,1.765),(.300,1.736),(.202,1.69),(.134,1.64),(.108,1.57)]
def inset(P,k):
    x=sum(x for x,z in P)/len(P);z=sum(z for x,z in P)/len(P)
    return [(x+(a-x)*k,z+(b-z)*k) for a,b in P]
def pane(m,P,a,b,col,axis='X',inner=None,bend=None):
    # A closed stamped panel; ring form has a true opening, not overlapping opaque glass.
    B=bmesh.new(); n=len(P)
    def pt(x,z,depth):
        d=depth+(bend(x,z) if bend else 0)
        return (d,x,z) if axis=='X' else (x,d,z)
    rows=[[B.verts.new(pt(x,z,d)) for x,z in P] for d in (a,b)]
    for i in range(n):
        j=(i+1)%n;B.faces.new((rows[0][i],rows[0][j],rows[1][j],rows[1][i]))
    if inner:
        ins=[[B.verts.new(pt(x,z,d)) for x,z in inner] for d in (a,b)]
        for i in range(n):
            j=(i+1)%n
            B.faces.new((ins[0][j],ins[0][i],ins[1][i],ins[1][j]))
            for k in (0,1):B.faces.new((rows[k][i],rows[k][j],ins[k][j],ins[k][i]))
    else:
        B.faces.new(rows[0]);B.faces.new(rows[1])
    bmesh.ops.recalc_face_normals(B,faces=B.faces[:]);m.add(B,col,0,None,64)
def side(m,C,C2):
    # Cab structural sill, pillars and crown surround door opening.
    for s in (-1,1):
        m.T=Matrix.Diagonal((1,s,1,1))
        pane(m,SIDE,.61,.682,C,'Y',inset(DOOR,1.035),lambda x,z:-.022*((z-.45)/1.2)**2)
        m.T=Matrix()
    # Longitudinal roof shell, with rounded cross-section across the vehicle.
    def roofz(y):return 1.655+.08*(1-(abs(y)/.65)**2)
    B=bmesh.new(); roofs=[]
    for thickness in (0,-.024):
        rows=[]
        for x in (-.425,-.36,-.18,.06,.22,.33,.41):
            end=max(0,x-.2)*.73
            rows.append([B.verts.new((x,y,roofz(y)-end+thickness)) for y in [i*.65/8 for i in range(-8,9)]])
        roofs.append(rows)
    for k in (0,1):
        rows=roofs[k]
        for i in range(len(rows)-1):
            for j in range(16):B.faces.new((rows[i][j],rows[i][j+1],rows[i+1][j+1],rows[i+1][j]))
    for i in range(len(roofs[0])-1):
        for j in (0,16):B.faces.new((roofs[0][i][j],roofs[0][i+1][j],roofs[1][i+1][j],roofs[1][i][j]))
    for i in (0,len(roofs[0])-1):
        for j in range(16):B.faces.new((roofs[0][i][j],roofs[0][i][j+1],roofs[1][i][j+1],roofs[1][i][j]))
    bmesh.ops.recalc_face_normals(B,faces=B.faces[:]);assert all(e.is_manifold for e in B.edges);m.add(B,C,0,None,70)
    m.box((.185,0,.39),(1.24,1.30,.09),C2,.025)
    # Front cowl under sloping windshield, rear bulkhead is existing cargo wall.
    haut(m,[(.62,.42),(.89,.42),(.89,.90),(.73,1.035),(.61,1.015)],1.27,C,.055)
    haut(m,[(.55,.40),(1.52,.40),(1.64,.45),(1.70,.60),(1.67,.75),(1.57,.85),(1.35,.96),(1.06,1.015),(.55,1.07)],1.02,C,.10)
    for i in range(7):m.box((1.02,-.30+i*.1,1.005-.018*abs(i-3)),(.80,.020,.022),C2,.009,(0,.115,0))
    loft(m,bogen(wb+.015,.22,.44),bogen(wb-.015,.19,.44),x0,x1,C);platte(m,bogen(wb+.005,.21,.44),x1-.02,x1+.02,C)
    loft(m,bogen(wb+.035,.24,.44),bogen(wb-.018,.187,.44),x0-.02,x0+.05,C2);loft(m,bogen(wb+.03,.235,.44),bogen(wb,.205,.44),x1-.03,x1+.03,C2)
    # Rear opening top trim follows arch, no rectangular obstruction behind doors.
    for s in (-1,1):
        for i in range(13):
            x=x0+.12+i*(x1-x0-.24)/12;lo=.52 if abs(x+1.22)>.40 else .79;m.zyl((x,s*(wb+.016),(lo+1.70)/2),.019,1.70-lo,C,seg=10,bev=0)
        # Steering at full lock: front housing inner radius .415, 0.53..1.02 lateral span.
        koti(m,1.24,.29,.49,.53,1.04,s,C2,K=32);koti(m,-1.22,.29,.45,.69,.97,s,C,K=28)
# Reuse lamps, axles, bumpers, chassis, cargo floor; remove old cab window & handle blocks.
a=base[base.index('def rest('):base.index('W1,W2=')]
a=a.replace('m.box((.13,s*.645,1.26),(.50,.03,.33),GLAS,.02); m.box((.13,s*.660,1.26),(.025,.02,.33),DUNKEL,.004); m.ring if False else None; m.box((.02,s*.700,.92),(.13,.02,.03),CHROM,.006)','pass')
a=a.replace('m.box((.505,0,1.30),(.03,1.04,.40),GLAS,.01,(0,-.52,0)); [m.box((.55,s*.05,1.18),(.02,.36,.015),GUMMI,.003,(0,0,s*.35)) for s in(-1,1)]','pass')
# End within each wheel hub; front/rear track differs and the body rocks relative to wheels.
a=a.replace('[m.stab((x,-.78,.29),(x,.78,.29),.032,EISEN) for x in(1.24,-1.22)]', '[m.stab((x,-half,.29),(x,half,.29),.032,EISEN) for x,half in ((1.24,.84),(-1.22,.79))]')
exec(a)
def extras(m):
    rest(m)
    # Windscreen follows the sloped frame and is rounded by its outline.
    def glass(w,col,off):
        pts=[(.70+off,-w*.94,1.05),(.70+off,w*.94,1.05),(.67+off,w,1.11),(.43+off,w*.90,1.48),(.375+off,w*.75,1.55),(.375+off,-w*.75,1.55),(.43+off,-w*.90,1.48),(.67+off,-w,1.11)]
        B=bmesh.new();rr=[[B.verts.new((x+d,y,z)) for x,y,z in pts] for d in (-.006,.006)];B.faces.new(rr[0]);B.faces.new(rr[1]);[B.faces.new((rr[0][i],rr[0][(i+1)%8],rr[1][(i+1)%8],rr[1][i])) for i in range(8)];bmesh.ops.recalc_face_normals(B,faces=B.faces[:]);m.add(B,col,0,None,60)
    glass(.64,DUNKEL,.006);glass(.594,GLAS,.026)
    m.stab((.67,0,1.09),(.405,0,1.53),.012,DUNKEL,12)
    for y in(-.25,.25):
        m.box((-.075,y,.63),(.45,.40,.105),hx('705F4D'),.035)
        m.box((-.255,y,.88),(.12,.40,.47),hx('705F4D'),.045,(0,-.14,0))
    m.box((.53,0,.94),(.24,1.13,.14),DUNKEL,.035)
    m.stab((.48,-.28,.96),(.22,-.28,1.10),.018,EISEN,12);m.ring((.22,-.28,1.10),.17,.016,GUMMI,'X',seg=30,rot=(0,.40,0))
# Door shells are built around their hinge exactly; no opaque plane covers glass.
def rearpanel(m,C,C2):
    pane(m,REAR,-.040,-.009,C,'X',RWIN,lambda y,z:-.012*(1-(y/.68)**2)*sin(pi*(z-.48)/1.43))
    for y in (.16,.26,.36,.46,.56):m.zyl((-.051,y,.78),.012,.38,C2,seg=14,bev=.004)
def reartrim(m):
    pane(m,RWIN,-.048,-.015,DUNKEL,'X',inset(RWIN,.88))
    pane(m,inset(RWIN,.885),-.030,-.019,GLAS)
    m.box((-.060,.625,1.03),(.036,.038,.115),CHROM,.012)
    for z in(.64,1.60):m.zyl((-.018,.010,z),.023,.095,CHROM,seg=14)
def frontpanel(m,C,C2):
    H=.70; P=[(x-H,z) for x,z in DOOR]; Q=[(x-H,z) for x,z in WIN]
    pane(m,P,-.006,.030,C,'Y',Q,lambda x,z:-.022*((z-.45)/1.2)**2)
    m.stab((-.96,.031,.91),(-.11,.031,.91),.010,C2,12)
def fronttrim(m):
    Q=[(x-.70,z) for x,z in WIN]
    bend=lambda x,z:-.022*((z-.45)/1.2)**2
    pane(m,Q,-.002,.036,DUNKEL,'Y',inset(Q,.88),bend)
    pane(m,inset(Q,.885),.014,.028,GLAS,'Y',None,bend)
    m.box((-.825,.044,.948),(.135,.032,.027),CHROM,.009)
    for z in(.62,.95):m.zyl((.003,.009,z),.023,.076,CHROM,seg=18)
def mirror(m):
    m.bm.transform(Matrix.Diagonal((1,-1,1,1)));bmesh.ops.reverse_faces(m.bm,faces=m.bm.faces[:]);m.bm.normal_update()
for n,fun in [('VBlech',lambda m:side(m,WHITE,DARK)),('VRest',extras),('VEnte',lambda m:(side(m,ENTE,ENTE2),extras(m)))]:
    m=M();fun(m);fertig('SM_V14_'+n,m)
for suffix in ('','L'):
    for n,fun in [('VTuerB',lambda m:rearpanel(m,WHITE,DARK)),('VTuerR',reartrim),('VFrontB',lambda m:frontpanel(m,WHITE,DARK)),('VFrontR',fronttrim)]:
        m=M();fun(m)
        if suffix:mirror(m)
        fertig('SM_V14_'+n+suffix,m)
# Narrower realistic tire, hub pivot at wheel center; wheels share exact axle & rolling radius.
m=M();m.ring((0,0,0),.237,.054,GUMMI,'Y',flach=.92,seg=56)
for a in [i*pi/24 for i in range(48)]:m.box((cos(a)*.282,0,sin(a)*.282),(.016,.075,.016),DUNKEL,.004,(0,-a,0))
m.zyl((0,.003,0),.188,.068,CREME,'Y',seg=40);m.ring((0,.040,0),.165,.010,hx('C8352C'),'Y',seg=40)
m.zyl((0,.046,0),.065,.033,CHROM,'Y',seg=24);[m.zyl((cos(a)*.112,.045,sin(a)*.112),.018,.012,DUNKEL,'Y',seg=16,bev=0) for a in[i*pi/3 for i in range(6)]]
fertig('SM_V14_VRad',m)
for o in L:
    bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
    bpy.ops.export_scene.fbx(filepath=OUT+o.name+'.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',bake_anim=False,colors_type='SRGB')
    print('KZ_V14',o.name,len(o.data.vertices),len(o.data.polygons),flush=True)