# 1.8: Baeume mit Aesten und echten Blattzweigen, Hecke, Busch, Gras; Haende als Arbeitshandschuhe. Meter
q=open('D:/BuildTheEiffel/Modelle/modelle.py',encoding='utf8').read(); exec(q[:q.index('# ---------------------------------------------------------------- Block')])
random.seed(4); r=random.Random(12); LM=bpy.data.materials.new('Laub'); rnd=r.uniform
def fert2(n,m,laub=None): # laub: bmesh mit Karten, zweiter Stoff
    me=bpy.data.meshes.new(n); m.bm.to_mesh(me); m.bm.free(); me.color_attributes.active_color_index=0; me.color_attributes.render_color_index=0; [me.materials.append(x) for x in MS]; o=bpy.data.objects.new(n,me); bpy.context.scene.collection.objects.link(o); L.append(o); return o
class K:
    def __init__(s): s.b=bmesh.new(); s.la=s.b.loops.layers.color.new('Col'); s.uv=s.b.loops.layers.uv.new('UV')
    def karte(s,p,auf,nn,g,tile,col): # Stiel bei p, waechst entlang auf, Flaeche zeigt nach nn; leicht geknickt
        auf=auf.normalized(); w=auf.cross(nn).normalized(); nn=w.cross(auf).normalized(); u0,v0=(tile%2)*.5,.5-(tile//2)*.5; kn=g*rnd(.06,.16); V=[[s.b.verts.new(p+auf*(t*g)+w*(x*g)-nn*(abs(x)*2*kn+(t-.5)**2*kn*1.5)) for x in(-.5,0,.5)] for t in(0,1)]
        for i in(0,1):
            f=s.b.faces.new((V[0][i],V[0][i+1],V[1][i+1],V[1][i])); f.smooth=True
            for l,(a,b) in zip(f.loops,((i*.5,0),(i*.5+.5,0),(i*.5+.5,1),(i*.5,1))): l[s.la]=(*col[:3],1); l[s.uv].uv=(u0+a*.5,v0+b*.5)
    def raus(s,n):
        me=bpy.data.meshes.new(n); s.b.to_mesh(me); s.b.free(); me.color_attributes.active_color_index=0; me.color_attributes.render_color_index=0; me.materials.append(LM); o=bpy.data.objects.new(n,me); bpy.context.scene.collection.objects.link(o); L.append(o); return o
def ast(m,a,b,r0,r1,col,seg=7,bieg=.1): # gebogener, sich verjuengender Ast
    a,b=Vector(a),Vector(b); d=b-a; s=Vector((rnd(-1,1),rnd(-1,1),rnd(0,1)))*d.length*bieg; n=3; P=[a+d*(i/n)+s*4*(i/n)*(1-i/n)*.5 for i in range(n+1)]
    for i in range(n):
        q=bmesh.new(); e=P[i+1]-P[i]; bmesh.ops.create_cone(q,cap_ends=False,segments=seg,radius1=r0+(r1-r0)*i/n,radius2=r0+(r1-r0)*(i+1)/n,depth=e.length*1.04); m.add(q,col,0,Matrix.Translation((P[i]+P[i+1])/2)@e.to_track_quat('Z','Y').to_matrix().to_4x4(),70)
    return P
def baum(nr,H,rs,KRO,rinde,gruen,tiles,dichte,gk,wurzel=True,laubnr=None):
    m=M(); oben=max(c[2] for c in KRO); mitte=Vector((0,0,sum(c[2]*c[3] for c in KRO)/sum(c[3] for c in KRO)))
    ast(m,(0,0,-.7),(0,0,H),rs*1.25,rs*.85,rinde,10,.02); sp=ast(m,(0,0,H-.1),(rnd(-.3,.3),rnd(-.3,.3),oben),rs*.85,rs*.2,rinde,8,.05)
    if wurzel: [ast(m,(cos(a)*rs*.5,sin(a)*rs*.5,.45),(cos(a)*rs*2.4,sin(a)*rs*2.4,-.15),rs*.55,rs*.2,rinde,6,.05) for a in[i*2*pi/6+rnd(-.3,.3) for i in range(6)]]
    k=K(); alle=[]
    for x,y,z,R,sx,sz in KRO: # jeder Kronenteil bekommt eigene Aeste
        c=Vector((x,y,z)); f=Vector((0,0,max(H*.8,min(z-R*.5*sz,oben-.6)))); ast(m,f,c,rs*.48,rs*.18,rinde,7,.08)
        for i in range(5): d=Vector((rnd(-1,1),rnd(-1,1),rnd(-.3,1))).normalized(); ast(m,c-d*.1,c+Vector((d.x*sx,d.y*sx,d.z*sz))*R*.8,rs*.17,rs*.05,rinde,5,.12)
        alle.append((c,R,sx,sz))
    for dn,gs in((1,1),(.27,1.75)):
        if gs>1: kN=k; k=K()
        for i,(c,R,sx,sz) in enumerate(alle):
            for _ in range(int(dn*dichte*R*R*(sx+sz)*.5)):
                d=Vector((r.gauss(0,1),r.gauss(0,1),r.gauss(0,1)+.15)).normalized(); t=rnd(.35,1.)**.6; t=min(t,.96); p=c+Vector((d.x*sx,d.y*sx,d.z*sz))*R*t
                if any(j!=i and Vector(((p.x-c2.x)/x2,(p.y-c2.y)/x2,(p.z-c2.z)/z2)).length<R2*.62 for j,(c2,R2,x2,z2) in enumerate(alle)): continue
                aus=(d+Vector((rnd(-.55,.55),rnd(-.55,.55),rnd(-.35,.45)))).normalized(); nn=Vector((rnd(-1,1),rnd(-1,1),rnd(-.2,1.3)))+d*.5; g=gk*gs*rnd(.8,1.25); tief=(p-mitte); hell=(.50+.38*t)*(.86+.22*max(-1,min(1,(p.z-c.z)/(R*sz))))*rnd(.86,1.14); w=rnd(0,1); co=misch(gruen[0],gruen[1],w); k.karte(p-aus*g*.55,aus,nn,g,r.choice(tiles),[max(0,min(1,v*hell**.45)) for v in co[:3]])
    fert2(f'SM_P_Baum{nr}',m); k.raus(f'SM_P_LaubF{nr}'); o=kN.raus(f'SM_P_Laub{nr}'); print('BAUM',nr,'Holz',len(L[-2].data.polygons),'Karten',len(o.data.polygons)//2)
G1,G2,G3=(hx('6E8A45'),hx('87993F')),(hx('7C9348'),hx('97A24C')),(hx('8A9A55'),hx('A0A459'))
baum(0,3.6,.24,((0,0,6.6,2.6,1,.95),(1.4,.7,5.3,1.9,1,.85),(-1.3,.9,5.6,2.0,1,.85),(.2,-1.5,5.4,2.0,1,.85),(.1,.2,8.6,1.8,1,1)),hx('6E6152'),G1,(0,1,3),29,1.5)
baum(1,3.4,.22,((0,0,6.2,2.4,1,1),(1.5,-.5,5.6,1.9,1,.85),(-1.4,-.7,5.2,1.8,1,.85),(-.3,1.5,5.9,2.0,1,.85),(.3,-.1,8.0,1.8,1,1.1)),hx('776A59'),G2,(0,1,3),29,1.45)
baum(2,5.6,.30,((0,0,9.4,3.1,1,.9),(2.0,.7,7.7,2.3,1,.8),(-1.9,1.0,8.3,2.4,1,.8),(.3,-2.1,7.9,2.3,1,.8),(.2,.4,12.0,2.3,1,1),(-.9,-.9,10.9,2.2,1,.9)),hx('A59C86'),G3,(2,),23,1.7)
baum(3,1.6,.20,((0,0,3.6,1.25,1,1.5),(0,0,6.2,1.3,1,1.7),(0,0,8.8,.95,1,1.7)),hx('6B5C4A'),(hx('5E7F40'),hx('70893F')),(1,3),60,1.05)
baum(5,1.9,.17,((0,0,3.9,1.6,1,.85),(1.2,.5,3.4,1.3,1,.8),(-1.1,.7,3.5,1.3,1,.8),(.2,-1.2,3.4,1.3,1,.8)),hx('57433A'),(hx('D9A0AE'),hx('EBC4CB')),(0,3),44,.95)
def kasten(k,g,z,gk,n,gruen,tiles): # geschnittene Form: Zweige liegen dicht auf den Flaechen
    x,y,h=g; F=[((1,0,0),y*h),((-1,0,0),y*h),((0,1,0),x*h),((0,-1,0),x*h),((0,0,1),x*y),((0,0,-1),x*y*.7 if z>1 else 0)]
    for nn,A in F:
        nn=Vector(nn); a=Vector((0,0,1)) if abs(nn.z)<.5 else Vector((1,0,0)); b=nn.cross(a)
        for _ in range(int(A*n)):
            h2=lambda v:abs(v.x)*x/2+abs(v.y)*y/2+abs(v.z)*h/2; s,t=rnd(-1,1),rnd(-1,1); p=Vector((0,0,z))+nn*(h2(nn)-gk*.10)+a*s*(h2(a)-gk*.3)+b*t*(h2(b)-gk*.3); w=rnd(0,2*pi); auf=a*cos(w)+b*sin(w)+nn*rnd(.0,.35); ho=(p.z-z)/h+.5; k.karte(p-auf.normalized()*gk*.5,auf,nn+Vector((rnd(-.4,.4),rnd(-.4,.4),rnd(-.4,.4))),gk*rnd(.8,1.2),r.choice(tiles),[v*(.72+.28*ho)*rnd(.9,1.08) for v in misch(gruen[0],gruen[1],rnd(0,1))[:3]])
m=M(); ast(m,(0,0,-.7),(0,0,3.6),.22,.16,hx('6E6152'),10,.02); [ast(m,(0,0,3.3),(cos(a)*1.7,sin(a)*1.7,5.2+rnd(-1,1)),.09,.03,hx('6E6152'),6) for a in[i*.9 for i in range(7)]]; m.box((0,0,5.2),(3.7,3.7,2.9),hx('2E3A20'),.6); fert2('SM_P_Baum4',m); k=K(); kasten(k,(4.7,4.7,3.9),5.2,1.35,4.2,G1,(0,1,3)); k.raus('SM_P_Laub4'); k=K(); kasten(k,(4.7,4.7,3.9),5.2,2.3,1.3,G1,(0,1,3)); k.raus('SM_P_LaubF4')
m=M(); [ast(m,(rnd(-.1,.1),rnd(-.1,.1),-.1),(cos(a)*.5,sin(a)*.5,.7),.03,.01,hx('5F5040'),5) for a in[i*.8 for i in range(8)]]; fert2('SM_P_Busch',m); k=K()
for (x,y,z,R) in((0,0,.45,.62),(.5,.2,.35,.45),(-.45,.25,.35,.48),(.05,-.45,.32,.45)):
    for _ in range(int(105*R*R)): d=Vector((r.gauss(0,1),r.gauss(0,1),abs(r.gauss(0,1))*.9)).normalized(); p=Vector((x,y,z))+d*R*rnd(.5,.9); k.karte(p-d*.25,d+Vector((rnd(-.6,.6),rnd(-.6,.6),rnd(-.2,.5))),Vector((rnd(-1,1),rnd(-1,1),rnd(0,1))),rnd(.42,.62),r.choice((0,1,3)),[v*(.75+.25*min(1,p.z)) for v in misch(*G1,rnd(0,1))[:3]])
k.raus('SM_P_Laub6')
m=M(); m.box((0,0,.72),(.62,1.94,1.36),hx('64803F'),.05); fert2('SM_P_BaumHecke',m); k=K(); kasten(k,(.92,2.1,1.62),.80,.62,20,(hx('5C7A3A'),hx('708841')),(0,1,3)); k.raus('SM_P_LaubHecke')
m=M(); b=bmesh.new(); la=b.loops.layers.color.new('Col') # Grasbueschel, schmale gebogene Halme
for i in range(46):
    a=rnd(0,2*pi); R=rnd(0,.42)**.8; x,y=cos(a)*R,sin(a)*R; h=rnd(.14,.34); w=rnd(.006,.011); n_=a+rnd(-.8,.8); bx,by=cos(n_)*h*rnd(.15,.6),sin(n_)*h*rnd(.15,.6); px,py=-sin(n_)*w,cos(n_)*w; V=[b.verts.new(p) for p in((x-px,y-py,-.02),(x+px,y+py,-.02),(x+bx*.35+px*.8,y+by*.35+py*.8,h*.6),(x+bx*.35-px*.8,y+by*.35-py*.8,h*.6),(x+bx,y+by,h))]
    for F,zz in(((0,1,2,3),(0,0,.6,.6)),((3,2,4),(.6,.6,1))):
        f=b.faces.new([V[j] for j in F])
        for l,z_ in zip(f.loops,zz): l[la]=(*misch(misch(hx('4C6128'),hx('8C9A4A'),z_),hx('A89B5C'),rnd(0,.35))[:3],1)
m.add(b,None,0) if False else None; me=bpy.data.meshes.new('SM_P_Gras'); b.to_mesh(me); me.color_attributes.active_color_index=0; me.color_attributes.render_color_index=0; me.materials.append(MS[0]); o=bpy.data.objects.new('SM_P_Gras',me); bpy.context.scene.collection.objects.link(o); L.append(o)
i=q.index('# ---------------------------------------------------------------- Ausgabe'); j=q.index("print('FARBE'"); exec(q[i:j]); print('GERAETE',{o.name:len(o.data.polygons) for o in L}); print('FERTIG')
