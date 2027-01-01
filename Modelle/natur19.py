# 1.19: dichtere Baumkronen aus kleineren Zweigen, echte Margeriten, gebrochene Erz- und Kohlebrocken. Meter
s=open('D:/BuildTheEiffel/Modelle/baeume18.py',encoding='utf8').read(); s=s[:s.index('def kasten(')]
s=s.replace('def baum(nr,H,rs,KRO,rinde,gruen,tiles,dichte,gk,wurzel=True,laubnr=None):','def baum(nr,H,rs,KRO,rinde,gruen,tiles,dichte,gk,wurzel=True,laubnr=None):\n    dichte*=1.55; gk*=.76')
s=s.replace("hx('57433A')","hx('7C6355')")
exec(s)
def blatt_(b,la,uv,P,col): # beidseitig, damit auch die Unterseite da ist
    for Q in(P,P[::-1]):
        f=b.faces.new([b.verts.new(p) for p in Q])
        for l in f.loops: l[la]=col(l.vert.co) if callable(col) else col
m=M(); b=bmesh.new(); la=b.loops.layers.color.new('Col'); uv=b.loops.layers.uv.new('UV'); G=[hx('5B7A32'),hx('6B8A3C'),hx('4E6C2C')]
for i in range(11):
    a=i*2.4+rnd(-.3,.3); R=.13*math.sqrt(i)*rnd(.8,1.2); h=rnd(.17,.33); p0=Vector((cos(a)*R,sin(a)*R,-.02)); n=Vector((rnd(-.5,.5),rnd(-.5,.5),1)).normalized(); p1=p0+Vector((n.x*.09,n.y*.09,h)); pm=(p0+p1)/2+Vector((rnd(-.02,.02),rnd(-.02,.02),0)); m.stab(p0,pm,.0042,G[i%3],5); m.stab(pm,p1,.0036,G[i%3],5)
    x=n.orthogonal().normalized(); y=n.cross(x); N_=13; r0=.011; r1=rnd(.034,.044); hae=rnd(-.006,.006)
    for k in range(N_):
        w=k*2*pi/N_+rnd(-.08,.08); d=x*cos(w)+y*sin(w); q=y*cos(w)-x*sin(w); br=.0085; t=.95+rnd(0,.05); c=(t,t,t*.97,1)
        blatt_(b,la,uv,[p1+d*r0-q*br*.5,p1+d*r0+q*br*.5,p1+d*(r1*.7)+q*br+n*(.004+hae*.4),p1+d*r1+q*br*.35+n*hae,p1+d*r1-q*br*.35+n*hae,p1+d*(r1*.7)-q*br+n*(.004+hae*.4)],c)
    T=Matrix.Translation(p1+n*.003)@n.to_track_quat('Z','Y').to_matrix().to_4x4(); q=bmesh.new(); bmesh.ops.create_uvsphere(q,u_segments=10,v_segments=6,radius=.0135); [setattr(v.co,'z',v.co.z*.5) for v in q.verts]; m.add(q,hx('E0A820'),0,T,80)
    for k in range(3): # schmale Blaetter am Boden
        w=rnd(0,2*pi); d=Vector((cos(w),sin(w),0)); q=Vector((-sin(w),cos(w),0)); l=rnd(.06,.11); blatt_(b,la,uv,[p0,p0+d*l*.5+q*.011+Vector((0,0,l*.75)),p0+d*l+Vector((0,0,l*.85)),p0+d*l*.5-q*.011+Vector((0,0,l*.75))],G[(i+k)%3])
me=bpy.data.meshes.new('t'); b.to_mesh(me); b.free(); m.bm.from_mesh(me); fertig('SM_P_Blume',m)
def brocken(m,c,r,F,sub,sd,sk=(1,1,1),seiten=15):
    z=random.Random(sd); E=[(Vector((z.gauss(0,1),z.gauss(0,1),z.gauss(0,1))).normalized(),z.uniform(.74,1.)) for _ in range(seiten)]; b=bmesh.new(); bmesh.ops.create_icosphere(b,subdivisions=sub,radius=1); o=Vector((sd*1.7,sd*.9,3))
    for v in b.verts:
        d=v.co.normalized(); R=min([h/max(d.dot(n),1e-3) for n,h in E if d.dot(n)>.05]+[1.15]); R*=1+.055*noise.noise(d*2.6+o)+.035*noise.noise(d*6.5+o)+.018*noise.noise(d*14+o)-.05*max(0,noise.noise(d*4.1+o*2)-.28); v.co=Vector((d.x*sk[0],d.y*sk[1],d.z*sk[2]))*R*r
    def col(p):
        q=Vector(p)/r; t=.5+.55*noise.noise(q*2.2+o)+.25*noise.noise(q*7+o); a=misch(F[0],F[1],t); ad=max(0,1-abs(noise.noise(q*1.9+o*3))*9); return misch(a,F[2],ad*.75)
    lb=b.loops.layers.color.new('Col'); b.loops.layers.uv.new('UV')
    for f in b.faces:
        f.smooth=True
        for l in f.loops: l[lb]=col(l.vert.co)
    for e in b.edges: e.smooth=e.calc_face_angle(0)<math.radians(26)
    for v in b.verts: v.co+=Vector(c)
    me=bpy.data.meshes.new('t'); b.to_mesh(me); b.free(); m.bm.from_mesh(me); bpy.data.meshes.remove(me)
for name,F,sd in(('SM_G_KnolleErz',(hx('7C4630'),hx('6C3523'),hx('B36136')),5),('SM_G_KnolleKohle',(hx('26272B'),hx('17181B'),hx('3A3C42')),40)):
    m=M(); brocken(m,(0,0,0),.86,F,5,sd,(1.08,.96,.84))
    for i in range(11): d=Vector((cos(i*2.4),sin(i*2.4),rnd(-.55,.75))).normalized(); brocken(m,d*rnd(.50,.72),rnd(.20,.40),F,4 if i<7 else 3,sd+i+1,(rnd(.8,1.15),rnd(.8,1.1),rnd(.75,1)),11)
    fertig(name,m)
Q=open('D:/BuildTheEiffel/Modelle/modelle.py',encoding='utf8').read(); i=Q.index('# ---------------------------------------------------------------- Ausgabe'); j=Q.index("print('FARBE'"); exec(Q[i:j])
print('GERAETE',{o.name:(sum(len(p.vertices)-2 for p in o.data.polygons),[round(v,2) for v in o.dimensions]) for o in L}); print('FERTIG')
