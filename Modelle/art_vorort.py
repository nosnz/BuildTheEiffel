
# Six original late-19th century Paris suburb buildings, same front-facing axes
# as VHaus, deliberately different massing. All dimensions in metres.
ROOT='D:/BuildTheEiffel/'
q=open(ROOT+'Modelle/modelle.py',encoding='utf8').read()
exec(q[:q.index('# ---------------------------------------------------------------- Block')])
random.seed(1889)
r=random.Random(1889)
STONE=hx('C6B59B'); LIMESTONE=hx('D8C8AD'); DARKSTONE=hx('948778')
BRICK=hx('A46C55'); BRICK_D=hx('82513E')
SLATE=hx('535864'); ZINC=hx('777E81'); TILE=hx('A65D44')
GLASS=hx('627A80'); DARKGLASS=hx('354751'); IRON=hx('404A47'); WOOD=hx('694934')
SILL=hx('D9CCB4'); RAIN=hx('717876'); PATINA=hx('526854')
def col(a,b=.075): return misch(a,BLACK if r.random()<.5 else WHITE,r.uniform(.01,b))
BLACK=hx('34312D'); WHITE=hx('E7DDC9')
def prism_y(m,profile,length,color,axis=0):
    old=m.T
    if axis: m.T=old@Matrix.Rotation(pi/2,4,'Z')
    b=bmesh.new(); rows=[[b.verts.new((x,y,z)) for x,z in profile] for y in(-length/2,length/2)]
    n=len(profile)
    b.faces.new(rows[0][::-1]); b.faces.new(rows[1])
    for i in range(n): j=(i+1)%n; b.faces.new([rows[0][i],rows[0][j],rows[1][j],rows[1][i]])
    bmesh.ops.recalc_face_normals(b,faces=b.faces[:]); m.add(b,color,0,None,15); m.T=old
def roofplane(m,a,b,length,tone,axis=0,style='tiles'):
    old=m.T
    if axis: m.T=old@Matrix.Rotation(pi/2,4,'Z')
    dx=b[0]-a[0]; dz=b[1]-a[1]; Ls=math.hypot(dx,dz); pitch=-math.atan2(dz,dx)
    cx=(a[0]+b[0])/2; cz=(a[1]+b[1])/2
    m.box((cx,0,cz),(Ls+.075,length,.11),tone,.012,(0,pitch,0))
    # Layered tile courses or fine standing seams, rather than a single plain slab.
    nu=max(3,round(Ls/(.39 if style=='tiles' else .58)))
    for i in range(nu):
        f=(i+.5)/nu; x=a[0]+dx*f; z=a[1]+dz*f
        if style=='tiles':
            nv=max(4,round(length/.64))
            for j in range(nv):
                y=-length/2+(j+.5)*length/nv
                m.box((x,y,z+.065),(Ls/nu+.03,length/nv-.016,.028),col(tone,.19),0,(0,pitch,0))
        else:
            m.box((x,0,z+.064),(Ls/nu-.015,length-.08,.018),col(tone,.10),0,(0,pitch,0))
    if style=='zinc':
        for y in range(int(length/.6)):
            yy=-length/2+.24+y*.60
            m.stab((a[0],yy,a[1]+.085),(b[0],yy,b[1]+.085),.012,misch(tone,BLACK,.2),6)
    m.T=old
def gable(m,D,W,H,R,tone,style='tiles',axis=0,wall=STONE):
    if axis: D,W=W,D
    prism_y(m,[(-D/2,H),(D/2,H),(0,H+R)],W,wall,axis)
    for sign in (-1,1):
        a=(sign*(D/2+.24),H-.11); b=(0,H+R+.04)
        roofplane(m,a,b,W+.45,tone,axis,style)
    old=m.T
    if axis: m.T=old@Matrix.Rotation(pi/2,4,'Z')
    m.zyl((0,0,H+R+.10),.075,W+.50,misch(tone,BLACK,.16),'Y',seg=10,bev=.008)
    for sign in(-1,1):
        m.zyl((sign*(D/2+.23),0,H-.06),.06,W+.4,RAIN,'Y',seg=10,bev=.005)
    m.T=old
def mansard(m,D,W,H,R,wall,tone):
    # Parisian zinc/slate roof: near-vertical lower shoulder, low upper roof.
    for sign in(-1,1):
        a=(sign*(D/2+.23),H-.10); b=(sign*(D*.32),H+R*.78); c=(0,H+R)
        roofplane(m,a,b,W+.44,tone,0,'zinc'); roofplane(m,b,c,W+.35,tone,0,'zinc')
    prism_y(m,[(-D/2,H),(D/2,H),(D*.32,H+R*.78),(0,H+R),(-D*.32,H+R*.78)],W,wall)
    m.zyl((0,0,H+R+.08),.065,W+.3,ZINC,'Y',seg=10,bev=.008)
    for sign in(-1,1):
        m.zyl((sign*D*.32,0,H+R*.78+.04),.035,W+.35,ZINC,'Y',seg=10,bev=.003)
def chimney(m,x,y,base,h=1.6,tone=BRICK):
    m.box((x,y,base+h/2),(.70,.78,h),tone,.018)
    for i in range(1,int(h/.21)):
        z=base+i*.21
        for sign in(-1,1):
            m.box((x+sign*.351,y,z),(.012,.76,.018),col(BRICK_D),0)
            m.box((x,y+sign*.391,z),(.68,.012,.018),col(BRICK_D),0)
    m.box((x,y,base+h+.06),(.87,.94,.13),STONE,.022)
    for sign in(-1,1):
        m.zyl((x,y+sign*.16,base+h+.25),.112,.3,TILE,seg=12,bev=.009)
def facade(m,side,fn):
    old=m.T; m.T=old@Matrix.Rotation(side,4,'Z'); fn(); m.T=old
def window(m,x,y,z,w=1.04,h=1.46,mode='stone',shutter=None,arch=False,flower=False,rail=False):
    # Visible recess, masonry surround, sill, mullions and independent shutter slats.
    m.box((x+.017,y,z),(.048,w+.2,h+.2),DARKSTONE,.015)
    m.box((x+.048,y,z),(.042,w,h),DARKGLASS,.012)
    m.box((x+.072,y,z),(.025,w-.10,h-.10),GLASS,.008)
    for a in(-1,1):
        m.box((x+.085,y+a*(w/2-.055),z),(.025,.075,h),SILL,.008)
        m.box((x+.085,y,z+a*(h/2-.05)),(.025,w,.075),SILL,.008)
    m.box((x+.09,y,z),(.033,.06,h-.06),SILL,.005)
    for hrow in(-.19,.18): m.box((x+.091,y,z+hrow*h),(.027,w-.04,.042),SILL,.005)
    m.box((x+.13,y,z-h/2-.12),(.26,w+.31,.14),STONE,.018)
    if arch:
        # Rounded stone voussoirs follow a true curved silhouette above the window.
        rr=w*.54
        for k in range(9):
            a=pi*(k+.5)/9
            m.box((x+.08,y+cos(a)*(rr+.10),z+h/2-.02+sin(a)*(rr+.10)),(.16,.18,.23),SILL,.014,(a-pi/2,0,0))
        m.box((x+.085,y,z+h/2+.06),(.09,w*.85,.15),GLASS,.012)
    else:
        m.box((x+.07,y,z+h/2+.105),(.18,w+.32,.17),STONE,.012)
    if shutter:
        for sign in(-1,1):
            yy=y+sign*(w*.73+.065)
            m.box((x+.088,yy,z),(.06,w*.46,h+.04),shutter,.013)
            for i in range(8):
                zz=z-h*.40+i*h*.80/7
                m.box((x+.125,yy,zz),(.029,w*.39,.047),misch(shutter,WHITE,.14),.003,(0,.24,0))
            for k in(-1,1): m.box((x+.15,yy,z+k*h*.34),(.023,w*.44,.065),misch(shutter,BLACK,.19),.004)
    if flower:
        m.box((x+.19,y,z-h/2+.02),(.31,w+.10,.23),WOOD,.018)
        for j in range(8):
            yy=y+(-.46+j*.13)*w
            m.ball((x+.21+r.uniform(-.065,.07),yy,z-h/2+.18),.10,misch(hx('40683C'),hx('719254'),r.random()),(1,1,1.3),1)
            if j%2==0: m.ball((x+.245,yy,z-h/2+.29),.052,hx('AE5A4E'),sub=1)
    if rail:
        # Small wrought-iron Juliet railing, deep enough to cast a readable shadow.
        for j in range(7):
            yy=y+(j-3)*w*.15; m.stab((x+.26,yy,z-h/2-.05),(x+.26,yy,z-h/2+.55),.016,IRON,8)
        m.stab((x+.27,y-w*.62,z-h/2+.57),(x+.27,y+w*.62,z-h/2+.57),.028,IRON,10)
def door(m,x,y,h=2.40,w=1.25,tone=WOOD,wide=False,porch=False):
    m.box((x+.035,y,h/2+.05),(.10,w+.27,h+.20),STONE,.025)
    m.box((x+.10,y,h/2+.05),(.075,w,h),tone,.025)
    for sign in(-1,1):
        for zz,hh in((h*.24,h*.40),(h*.64,h*.32)):
            m.box((x+.155,y+sign*w*.237,zz),(.04,w*.37,hh),misch(tone,BLACK,.22),.013)
    m.box((x+.152,y,h-.22),(.031,w*.84,.28),DARKGLASS,.008)
    m.stab((x+.18,y+w*.28,h*.46),(x+.18,y+w*.36,h*.46),.018,hx('9B814E'),8)
    for k in range(2): m.box((x+.42+.23*k,y,.18-.075*k),(.58+.23*k,w+.32+.26*k,.16),STONE,.022)
    if porch:
        m.box((x+.48,y,h+.38),(1.05,w+.75,.12),SLATE,.012,(0,-.18,0))
        for sign in(-1,1): m.stab((x+.18,y+sign*(w/2+.19),h-.15),(x+.86,y+sign*(w/2+.19),h+.35),.026,IRON,8)
def foundation(m,D,W,H,wall,band=True,brick=False):
    m.box((0,0,H/2),(D,W,H),wall,.032)
    m.box((0,0,.24),(D+.14,W+.14,.52),DARKSTONE,.018)
    if band: m.box((0,0,H-.11),(D+.24,W+.24,.20),STONE,.013)
    if brick:
        # Authentic staggered masonry at corners and base; muted rather than noisy.
        for i in range(int(H/.31)):
            z=.53+i*.31
            if z>=H-.13: break
            for sign in(-1,1):
                for sy in(-1,1):
                    m.box((sign*(D/2+.006),sy*(W/2-.25-.10*(i%2)),z),(.018,.58+.10*(i%2),.29),col(wall,.15),.009)
                    m.box((sign*(D/2-.28-.09*(i%2)),sy*(W/2+.008),z),(.62+.16*(i%2),.02,.29),col(wall,.16),.009)
        for i in range(int(H/.31)):
            z=.36+i*.31
            if z>=H-.1: break
            for sign in(-1,1):
                m.box((sign*(D/2+.012),0,z),(.018,W-.06,.012),BRICK_D,0)
                m.box((0,sign*(W/2+.012),z),(D-.06,.018,.012),BRICK_D,0)
    else:
        for sign in(-1,1):
            for sy in(-1,1):
                for i in range(int(H/.62)):
                    z=.56+i*.62
                    if z<H-.1: m.box((sign*D/2,sy*W/2,z),(.50 if i%2 else .34,.34 if i%2 else .50,.42),col(STONE,.09),.016)
def downpipe(m,x,y,H):
    m.stab((x+.15,y,.12),(x+.15,y,H-.18),.044,RAIN,10)
    for z in(.55,H*.4,H*.76):
        m.ring((x+.15,y,z),.046,.009,IRON,seg=12)
def dormer(m,x,y,z,wall,tone,wide=1.22):
    m.box((x-.48,y,z),(.92,wide,1.06),wall,.021)
    window(m,x,y,z,w=wide*.61,h=.82,arch=False)
    for sign in(-1,1):
        m.box((x-.42,y+sign*wide*.32,z+.64),(1.15,wide*.70,.09),tone,.012,(sign*.43,0,0))
def write(i,m):
    fertig('SM_Art_Haus'+str(i),m)

# 0 — modest limestone cottage, low broad slate roof and a single central dormer.
m=M(); D,W,H=7.65,10.4,3.8; front=D/2
foundation(m,D,W,H,LIMESTONE); gable(m,D,W,H,2.7,SLATE,'zinc',wall=LIMESTONE)
door(m,front,-.55,tone=hx('596452'),porch=True)
for y in(-3.30,2.6): window(m,front,y,1.86,1.15,1.42,shutter=hx('687653'),flower=y>0)
dormer(m,2.15,.85,H+1.05,LIMESTONE,SLATE,1.62); chimney(m,-1.7,-2.45,H+1.9,1.45)
downpipe(m,front,W/2-.22,H)
for deg in(-pi/2,pi/2): facade(m,deg,lambda:window(m,W/2,.45,1.78,1.01,1.35,shutter=hx('687653')))
write(0,m)

# 1 — tall red-brick maison de rapport, zinc mansard, arched window lintels.
m=M(); D,W,H=8.05,9.15,5.75; front=D/2
foundation(m,D,W,H,BRICK,brick=True); mansard(m,D,W,H,2.75,BRICK,SLATE)
m.box((0,0,3.02),(D+.19,W+.19,.14),STONE,.023)
door(m,front,-2.22,2.58,1.21,hx('504844'))
for y in(.45,2.65):
    window(m,front,y,1.67,1.19,1.62,arch=True)
for y in(-2.6,0,2.6):
    window(m,front,y,4.35,1.12,1.58,arch=True,rail=y==0)
for y in(-2.1,2.1): dormer(m,3.05,y,H+1.15,BRICK,ZINC,1.29)
chimney(m,-1.25,2.95,H+2.10,1.64); downpipe(m,front,-W/2+.22,H)
for deg in(-pi/2,pi/2):
    facade(m,deg,lambda:[window(m,W/2,0,z,1.07,1.30,arch=True) for z in(1.72,4.37)])
write(1,m)

# 2 — L-shaped garden house: staggered heights, a flank-facing terracotta gable.
m=M(); D,W,H=7.35,8.35,4.55; front=D/2
foundation(m,D,W,H,hx('E0CAB0')); gable(m,D,W,H,2.25,TILE,'tiles',1,wall=hx('E0CAB0'))
door(m,front,.30,tone=hx('775749'),porch=True)
for y in(-2.65,2.60): window(m,front,y,1.70,1.17,1.43,shutter=hx('786B54'),flower=True)
window(m,front,0,3.68,1.0,1.24,shutter=hx('786B54'))
chimney(m,-1.3,1.9,H+1.55,1.38)
old=m.T; m.T=old@Matrix.Translation((-1.4,-3.95,0))
foundation(m,4.9,3.45,2.95,hx('BFAE94')); gable(m,4.9,3.45,2.95,1.18,SLATE,'zinc')
window(m,2.45,0,1.48,.89,1.06,shutter=hx('786B54')); m.T=old
for deg in(-pi/2,pi/2): facade(m,deg,lambda:window(m,W/2,.4,1.8,1.01,1.3,shutter=hx('786B54')))
write(2,m)

# 3 — small village shop/atelier; tall carriage opening and an asymmetrical office roof.
m=M(); D,W,H=8.25,10.65,3.55; front=D/2
foundation(m,D,W,H,hx('AA8567'),brick=True); gable(m,D,W,H,1.85,TILE,'tiles',wall=hx('AA8567'))
door(m,front,-2.2,2.82,2.6,hx('65513E'),wide=True)
window(m,front,2.15,1.62,1.75,1.51,arch=True)
m.box((front+.10,2.15,2.98),(.18,2.35,.30),IRON,.025)
m.box((front+.225,2.15,2.97),(.05,2.13,.14),hx('C6AA74'),.015)
# Scalloped timber awning, pale canvas with restrained muted red stripes.
for i in range(9):
    y=2.15-1.10+i*.275; m.box((front+.40,y,2.66),(.77,.274,.07),hx('A59072') if i%2 else hx('B8A88C'),.012,(0,-.24,0))
for sign in(-1,1): m.stab((front+.07,2.15+sign*1.1,2.30),(front+.72,2.15+sign*1.1,2.64),.034,WOOD,8)
chimney(m,-2.1,-3.4,H+1.20,2.18,hx('88604B'))
for deg in(-pi/2,pi/2):
    facade(m,deg,lambda:[window(m,W/2,y,1.9,1.04,1.37,arch=True) for y in(-1.6,1.6)])
write(3,m)

# 4 — taller corner villa, projecting stone bay, copper-grey roof and balcony.
m=M(); D,W,H=8.0,9.55,5.35; front=D/2
foundation(m,D,W,H,hx('B8A99C')); mansard(m,D,W,H,2.30,hx('B8A99C'),ZINC)
door(m,front,-2.62,2.52,1.18,hx('4A5C56'),porch=True)
window(m,front,0,4.27,1.13,1.42,rail=True,arch=True)
window(m,front,-2.62,4.27,.98,1.38,arch=True)
m.box((front+.21,2.21,2.24),(.48,2.05,4.34),STONE,.028)
for zz in(1.78,3.91): window(m,front+.46,2.21,zz,1.23,1.39,rail=zz>3)
for sign in(-1,1): m.box((front+.45,2.21+sign*.96,2.21),(.28,.11,4.26),DARKSTONE,.017)
m.box((front+.22,2.21,4.52),(.93,2.37,.17),SLATE,.025,(0,-.12,0))
dormer(m,3.0,-1.0,H+1.02,hx('B8A99C'),ZINC,1.29); chimney(m,-1.2,3.05,H+1.76,1.55)
for deg in(-pi/2,pi/2): facade(m,deg,lambda:[window(m,W/2,y,z,1.00,1.43,arch=z>3) for y in(-1.4,1.45) for z in(1.65,4.20)])
write(4,m)

# 5 — taller narrow stone farmhouse with exposed gable and modest front porch.
m=M(); D,W,H=7.6,9.65,4.85; front=D/2
foundation(m,D,W,H,hx('D0BF9F')); gable(m,D,W,H,2.95,hx('98624B'),'tiles',1,wall=hx('D0BF9F'))
door(m,front,0,tone=hx('5A654F'),porch=True)
for y in(-2.7,2.7): window(m,front,y,1.71,1.1,1.43,shutter=hx('596A58'),flower=True)
for y in(-2.18,2.18): window(m,front,y,3.79,.96,1.34,shutter=hx('596A58'))
window(m,front,0,H+.95,.85,1.00,shutter=None)
# Gable edge trim and timber braces look like real loadbearing construction.
for sign in(-1,1):
    m.stab((front+.03,sign*W/2,H-.015),(front+.03,0,H+2.91),.082,WOOD,8)
    m.stab((front+.05,sign*2.35,H+.32),(front+.05,sign*.55,H+2.15),.034,WOOD,8)
chimney(m,-1.65,.90,H+2.35,1.25)
for deg in(-pi/2,pi/2): facade(m,deg,lambda:[window(m,W/2,0,z,.92,1.18,shutter=hx('596A58')) for z in(1.70,3.71)])
write(5,m)

# UV layout for the geometry: world-scale, plane-projected mapping so texture
# strata and roughness have coherent scale on walls, wood and roof.
for o in L:
    mesh=o.data
    uv=mesh.uv_layers.active
    if uv:
        for face in mesh.polygons:
            n=face.normal; a=max(range(3),key=lambda j:abs(n[j])); ix,iy=((1,2),(0,2),(0,1))[a]
            for li in face.loop_indices:
                p=mesh.vertices[mesh.loops[li].vertex_index].co
                uv.data[li].uv=(p[ix]*.65,p[iy]*.65)
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
    bpy.ops.export_scene.fbx(filepath=OUT+o.name+'.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',bake_anim=False,colors_type='SRGB')
    print('KZ_ART_HOUSE',o.name,len(mesh.vertices),len(mesh.polygons),flush=True)
print('KZ_ART_HOUSES_COMPLETE',flush=True)

