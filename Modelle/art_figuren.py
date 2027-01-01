# Original geometry pass: hand silhouettes, human-scale workers, forged tools and site landmarks.
# Blender background export only these new assets; existing FBX and uassets are not overwritten.
ROOT='D:/BuildTheEiffel/'
q=open(ROOT+'Modelle/modelle.py',encoding='utf8').read(); exec(q[:q.index('# ---------------------------------------------------------------- Block')])
leute=open(ROOT+'Modelle/leute.py',encoding='utf8').read(); exec(leute[leute.index('HA,HEMD,'):leute.index('def klein(')])
LEDER=hx('B68A60'); LEDERD=hx('8F6847'); NAHT=hx('805B3C'); HEMD=hx('D8D2BD'); BUND=hx('ADAB99')
def rundzug(m,pts,r,col):
    for a,b in zip(pts,pts[1:]): m.stab(a,b,r,col,10)
    for p in pts: m.ball(p,r,col,sub=2)
def glove(m,s=1):
    # Four distinct rounded, bent fingers wrapping the vertical tool grip; thumb on opposite side.
    m.ball((.026,-s*.008,0),.041,LEDER,(1.18,.85,.85),3)
    for i,z in enumerate((-.031,-.010,.011,.032)):
        r=(.011,.012,.012,.010)[i]; a=.039+.006*(i in (1,2))
        pts=[(a,-s*.025,z),(.065,-s*.025,z),(.081,-s*.008,z),(.078,s*.018,z),(.058,s*.025,z)]
        rundzug(m,pts,r,LEDER)
    rundzug(m,[(.001,s*.013,.023),(.020,s*.037,.031),(.043,s*.042,.026),(.058,s*.034,.014)],.015,LEDER)
    # Top-panel knuckle quilting and wrist seam, following actual palm size.
    for z in (-.021,0,.021): m.stab((.013,-s*.036,z),(.041,-s*.035,z),.0025,NAHT,6)
    m.zyl((-.015,0,0),.039,.038,LEDERD,'X',r2=.043,seg=22,bev=.004)
    m.ring((-.027,0,0),.039,.002,NAHT,'X',seg=22)
def handview(s):
    m=M(); m.dreh([(.0,-.96),(.063,-.96),(.061,-.72),(.056,-.47),(.050,-.28),(.047,-.15),(.050,-.124),(.045,-.104)],HEMD,24)
    m.bm.transform(Matrix.Rotation(pi/2,4,'Y')); m.zyl((-.105,0,0),.047,.042,BUND,'X',r2=.045,seg=22,bev=.003)
    m.zyl((-.060,0,0),.040,.085,LEDERD,'X',r2=.043,seg=22,bev=.004)
    m.ring((-.094,0,0),.043,.0025,NAHT,'X',seg=22)
    glove(m,s); return m
for s,n in ((1,'R'),(-1,'L')): fertig('SM_F_ArtHand'+n,handview(s))
# Real adult proportions: retain original Belle Epoque facial character, reduce caricature size.
def mensch(m):
    rumpf(m)
    for v in m.bm.verts:
        x,y,z=v.co
        if z>1.33: v.co=(x*.72,y*.72,1.52+(z-1.52)*.76)
        else: v.co=(x*.91,y*.87,z)
def halstuch(m):
    tuch(m)
    for v in m.bm.verts: v.co.x*=.88; v.co.y*=.87
m=M(); mensch(m); fertig('SM_F_ArtRumpf',m)
m=M(); halstuch(m); fertig('SM_F_ArtTuch',m)
def menscharm(m,s=1):
    m.ball((0,0,-.01),.070,HEMD,(1,.95,1.05),2); m.stab((0,0,0),(0,0,-.26),.052,HEMD,16)
    m.ring((0,0,-.267),.044,.019,BUND,seg=18); m.stab((0,0,-.27),(0,0,-.43),.034,LEDERD,14)
    m.T=Matrix.Translation((0,0,-.435))@Matrix.Rotation(pi/2,4,'Y'); glove(m,s); m.T=Matrix()
for s,n in ((1,'R'),(-1,'L')):
    m=M(); menscharm(m,s); fertig('SM_F_ArtArm'+n,m)
m=M(); bein(m); m.bm.transform(Matrix.Diagonal((.90,.84,1,1))); fertig('SM_F_ArtBein',m)
# Training grip centered on the *actual* 35 mm-radius bar, 40 mm internal radius.
# Non-overlapping geometry; separate scalable forearm from rigid grip.
def benchgrip(s):
    m=M(); m.ball((-.073,0,0),.039,LEDER,(.75,1.05,.95),3)
    for y in (-.032,-.011,.011,.032):
        m.ring((0,y,0),.049,.009,LEDER,'Y',seg=24)
    m.ball((-.013,s*.044,.045),.013,LEDER,(2.3,.75,.9),2)
    m.zyl((-.110,0,0),.031,.055,LEDERD,'X',r2=.038,seg=18,bev=.004)
    m.ring((-.132,0,0),.033,.0025,NAHT,'X',seg=22); return m
for s,n in ((1,'R'),(-1,'L')): fertig('SM_F_ArtBenchGrip'+n,benchgrip(s))
m=M(); m.dreh([(.0,-1),(.058,-1),(.057,-.65),(.045,-.32),(.038,-.06),(.036,0),(.0,0)],HEMD,22); m.bm.transform(Matrix.Rotation(pi/2,4,'Y')); m.zyl((-.020,0,0),.037,.04,BUND,'X',seg=20,bev=.002); fertig('SM_F_ArtBenchArm',m)
# Watertight shovel with explicit front, back and rounded perimeter rather than broken solidify faces.
# Original tool socket, grip and orientation retained.
def deckblatt(m,w,h,z0,col,spitz=.85,ax='Z',x0=0,woelb=.05):
    b=bmesh.new(); nu,nv=12,14; grid=[]
    for side in (-1,1):
        g=[]
        for j in range(nv+1):
            v=j/nv; row=[]
            taper=1 if v<.55 else 1-((v-.55)/.45)**2*spitz
            for i in range(nu+1):
                u=i/nu*2-1; y=u*w*.5*taper; z=v*h-(.055*h)*v**4*abs(u)**1.5
                x=woelb*u*u+.035*v+side*.005
                row.append(b.verts.new((x,y,z)))
            g.append(row)
        grid.append(g)
    for s,g in enumerate(grid):
        for j in range(nv):
            for i in range(nu):
                face=(g[j][i],g[j][i+1],g[j+1][i+1],g[j+1][i]); b.faces.new(face if s else face[::-1])
    border=[(0,i) for i in range(nu+1)]+[(j,nu) for j in range(1,nv+1)]+[(nv,i) for i in range(nu-1,-1,-1)]+[(j,0) for j in range(nv-1,0,-1)]
    for a,c in zip(border,border[1:]+border[:1]):
        j,i=a; k,l=c; b.faces.new((grid[0][j][i],grid[0][k][l],grid[1][k][l],grid[1][j][i]))
    bmesh.ops.recalc_face_normals(b,faces=b.faces[:]); assert all(e.is_manifold for e in b.edges)
    T=Matrix.Translation((x0,0,z0))@(Matrix() if ax=='Z' else Matrix.Rotation(pi/2,4,'Y'))@Matrix.Rotation(pi,4,'Z'); m.add(b,col,0,T,38)
# Tool stock, oval tapered wood handles and continuously forged curved pick heads.
fein=open(ROOT+'Modelle/fein.py',encoding='utf8').read(); pos=fein.index('def schraube('); exec(fein[fein.index('EISEN='):pos] if 'EISEN=' in fein[:pos] else '')
# local colors for forged iron, wood and trim
EISEN=hx('4B5054'); EISEN2=hx('697078'); CHROM=hx('9BA1A3'); SCHW=hx('333538'); HOLZ=hx('A47542'); HOLZ2=hx('805A38'); GELB=hx('D4A04A'); LACKR=hx('8D3E34'); TUERKIS=hx('3D7471')
def stiel(m,l,c=HOLZ):
    m.dreh([(.0,-.13),(.017,-.13),(.023,-.08),(.022,.05),(.019,l*.46),(.022,l*.85),(.026,l),(.0,l)],c,20)
    m.ring((0,0,l-.055),.023,.003,HOLZ2,seg=20)
def pickhead(m,up=False):
    # One forged mesh; flattened cross-section, curved point, opposite broadened chisel edge.
    b=bmesh.new(); rings=[]; n=16; half=.37 if not up else .405
    for i in range(25):
        t=-1+i/12; x=t*half; z=.695-.12*t*t+.015*t; a=abs(t)
        ry=(.034*(1-a)**.5+.004) if t>=0 else (.032*(1-a)+.028*a+.004)
        rz=(.043*(1-a)**.65+.005) if t>=0 else (.040*(1-a)+.013*a+.004)
        rings.append([b.verts.new((x,cos(j*2*pi/n)*ry,z+sin(j*2*pi/n)*rz)) for j in range(n)])
    for i in range(len(rings)-1):
        for j in range(n): b.faces.new((rings[i][j],rings[i][(j+1)%n],rings[i+1][(j+1)%n],rings[i+1][j]))
    b.faces.new(rings[0][::-1]); b.faces.new(rings[-1]); bmesh.ops.recalc_face_normals(b,faces=b.faces[:]); assert all(e.is_manifold for e in b.edges)
    def tint(p): t=min(1,max(0,(abs(p.x)/half-.70)*3.3)); return misch(EISEN2,CHROM,t)
    m.add(b,tint,0,scharf=35); m.zyl((0,0,.665),.037,.095,EISEN,seg=20,bev=.009); m.box((0,0,.726),(.040,.035,.018),HOLZ2,.004)
m=M(); stiel(m,.62); m.box((0,0,-.15),(.027,.16,.038),HOLZ2,.010); m.zyl((0,0,.62),.03,.12,EISEN,seg=18); deckblatt(m,.26,.32,.64,CHROM); fertig('SM_Z_ArtS',m)
m=M(); stiel(m,.66); pickhead(m); fertig('SM_Z_ArtP',m)
# Reuse existing powered-tool housings, change only actual blade and forged manual pick head.
up=open(ROOT+'Modelle/grabzeug.py',encoding='utf8').read(); a=up.index('def griffD'); b=up.index('def blatt('); exec(up[a:b]); a=up.index('def koerper'); b=up.index('m=M(); koerper(m,GELB)',a); exec(up[a:b]); LACKT=TUERKIS; LACKB=hx('34566D'); DIA=hx('BFE9F2')
m=M(); stiel(m,.60,hx('6E4526')); griffD(m,SCHW); m.zyl((0,0,.58),.031,.16,EISEN,seg=16); deckblatt(m,.29,.35,.64,CHROM); fertig('SM_Z_ArtS1',m)
m=M(); stiel(m,.58,LACKR); griffD(m,SCHW); m.zyl((0,0,.10),.030,.16,SCHW,seg=16); m.zyl((0,0,.57),.034,.18,EISEN,seg=16); deckblatt(m,.36,.40,.64,CHROM,.45,woelb=.08); [m.stab((-.012,s*.11,.66),(-.05,s*.10,.98),.007,EISEN,6) for s in(-1,1)]; fertig('SM_Z_ArtS2',m)
m=M(); koerper(m,GELB); schlauch(m); m.zyl((.38,0,.13),.022,.16,CHROM,'X',seg=18); m.box((.47,0,.13),(.05,.09,.03),EISEN,.008); deckblatt(m,.20,.30,.13,CHROM,.30,'X',.48,.02); fertig('SM_Z_ArtS3',m)
m=M(); stiel(m,.66,LACKR); m.zyl((0,0,-.04),.026,.15,SCHW,seg=18); pickhead(m,True); fertig('SM_Z_ArtP1',m)
# Original landmarks: iron mine entrance, water tower, and workshop canopy built as one visual language.
CREME=hx('E5D4AF'); OLIV=hx('53655B'); DACH=hx('8A4936'); EICHE=hx('79563A'); GOLD=hx('C4A05D')
def schildtext(m,s,z,x,scale):
    # Generate text as actual mesh, then assign a consistent painted ivory pigment.
    cu=bpy.data.curves.new('sign','FONT'); cu.body=s; cu.align_x='CENTER'; cu.align_y='CENTER'; cu.size=scale; cu.extrude=.002
    ob=bpy.data.objects.new('sign',cu); bpy.context.scene.collection.objects.link(ob); bpy.context.view_layer.objects.active=ob; ob.select_set(True); bpy.ops.object.convert(target='MESH'); ob=bpy.context.object
    b=bmesh.new(); b.from_mesh(ob.data); bmesh.ops.triangulate(b,faces=b.faces[:]); m.add(b,CREME,0,Matrix.Translation((x,0,z))@Matrix.Rotation(pi/2,4,'Z')@Matrix.Rotation(pi/2,4,'X')); bpy.data.objects.remove(ob,do_unlink=True)
m=M();
for s in(-1,1):
    y=s*2.15; m.box((0,y,.10),(.38,.38,.20),CREME,.03); m.box((0,y,1.58),(.19,.21,2.96),OLIV,.015); m.box((0,y,3.06),(.33,.31,.16),OLIV,.03); m.ball((0,y,3.22),.115,GOLD,(.8,.8,1.15),2)
    m.stab((0,y,2.50),(0,s*1.6,3.03),.06,OLIV,12)
m.box((0,0,2.99),(.20,3.8,.48),OLIV,.045); m.box((.11,0,3.0),(.016,3.62,.35),EICHE,.008); schildtext(m,'CARRIERE  -  MINE',3.0,.13,.23); fertig('SM_Art_MineGate',m)
m=M();
for x in(-1.32,1.32):
    for y in(-1.32,1.32):
        m.box((x,y,.18),(.66,.66,.36),CREME,.07); m.stab((x,y,.34),(x*.72,y*.72,7.2),.12,OLIV,16)
for z0,z1 in((1.7,4.0),(4.0,6.6)):
    for s in(-1,1):
        m.stab((s*1.23,-1.23,z0),(s*.9,.9,z1),.065,OLIV,12); m.stab((-1.23,s*1.23,z0),(.9,s*.9,z1),.065,OLIV,12)
m.zyl((0,0,7.6),2.02,.35,OLIV,seg=40,bev=.04); m.zyl((0,0,8.75),1.85,2.2,EICHE,seg=48,bev=.08); [m.ring((0,0,z),1.86,.045,OLIV,seg=44) for z in(7.86,8.42,9.12,9.68)]; m.zyl((0,0,10.05),2.03,.5,DACH,r2=.05,seg=40,bev=.02); m.ball((0,0,10.35),.12,GOLD,sub=2); fertig('SM_Art_WaterTower',m)
m=M();
for x in(-4.2,0,4.2):
    for y in(-2.7,2.7):
        # Keep the workshop's front approach and line of sight unobstructed.
        if x==0 and y>0: continue
        m.box((x,y,.12),(.42,.42,.24),CREME,.03); m.stab((x,y,.24),(x,y,3.35),.11,OLIV,16); m.stab((x,y,2.62),(x+( .55 if x<0 else -.55),y,3.3),.065,OLIV)
for s in(-1,1):
    m.stab((-4.55,s*2.8,3.31),(4.55,s*2.8,3.31),.13,EICHE,12); m.box((0,s*1.43,3.70),(9.15,3.04,.10),DACH,.022,(-s*.20,0,0)) # roof falls outward, aligned with rafters
    for x in range(-4,5): m.stab((x,s*2.84,3.40),(x,0,3.96),.052,OLIV)
m.box((0,0,3.99),(9.25,.25,.13),DACH,.04)
# Blender +Y imports to Unreal -Y (the workbench's open face). Keep fascia there,
# not on the rear; no change to five support posts, beams or footprint.
m.box((0,3.06,3.44),(4.9,.07,.60),OLIV,.02); [m.stab((x,2.80,3.34),(x,3.05,3.34),.03,OLIV) for x in(-1.9,0,1.9)] # vor der Traufe, sonst schneidet das Dach die Schrift ab
# Existing glyph generator faces +X on the side. Turn it to +Y so the text is
# upright and reads left-to-right from the clear workbench entrance.
m.T=Matrix.Rotation(pi/2,4,'Z'); schildtext(m,'ATELIER  EIFFEL',3.44,3.10,.38); m.T=Matrix()
fertig('SM_Art_WorkCanopy',m)
# Export only newly named assets. No original file writes.
for o in L:
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
    bpy.ops.export_scene.fbx(filepath=OUT+o.name+'.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',bake_anim=False,colors_type='SRGB')
    print('KZ_ART_GEOM',o.name,len(o.data.vertices),len(o.data.polygons),flush=True)
print('KZ_ART_GEOM_COMPLETE',flush=True)
