# Erz und Kohle als kantige Bruchstuecke statt Kugeln: konvexe Huellen um zufaellige Punkte
q=open('D:/BuildTheEiffel/Modelle/modelle.py',encoding='utf8').read(); exec(q[:q.index('# ---------------------------------------------------------------- Block')])
random.seed(31); rnd=random.uniform
def bruch(m,c,r,col,n=15):
    b=bmesh.new(); s=[rnd(.75,1.2) for _ in range(3)]; P=[]
    for i in range(n): d=Vector((random.gauss(0,1),random.gauss(0,1),random.gauss(0,1))).normalized(); P.append(b.verts.new([d[k]*s[k]*r*rnd(.82,1.05) for k in range(3)]))
    h=bmesh.ops.convex_hull(b,input=P); w=[v for v in b.verts if not v.link_faces]; bmesh.ops.delete(b,geom=w,context='VERTS'); bmesh.ops.bevel(b,geom=b.edges[:],offset=r*.035,segments=1,affect='EDGES'); bmesh.ops.recalc_face_normals(b,faces=b.faces[:]); m.add(b,col,0,Matrix.Translation(c))
for name,F in(('SM_G_Erz',('8A4530','7A3C2B','96502F','6E3A30')),('SM_G_Kohle',('26262A','1D1D20','2C2B2D','222226'))):
    m=M(); O=[(0,0,-.02,.33),(.27,.10,-.05,.24),(-.25,.14,-.04,.25),(.06,-.24,-.05,.24),(.12,.12,.20,.21),(-.14,-.08,.19,.20),(.30,-.18,-.12,.15),(-.30,-.17,-.12,.16),(-.02,.29,-.10,.17)]
    for i,(x,y,z,r) in enumerate(O): bruch(m,(x+rnd(-.03,.03),y+rnd(-.03,.03),z),r,hx(F[i%4]))
    fertig(name,m)
i=q.index('# ---------------------------------------------------------------- Ausgabe'); j=q.index("print('FARBE'"); exec(q[i:j]); print('GESTEIN',{o.name:(len(o.data.polygons),[round(x,2) for x in o.dimensions]) for o in L}); print('FERTIG')
