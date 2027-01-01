# 1.9: Schaufeln und Hacken in vier Ausbaustufen. S1,S2,P1 mit Stiel nach oben; S3,S4,P2,P3,P4 liegen wie der Drucklufthammer laengs +X in beiden Haenden
q=open('D:/BuildTheEiffel/Modelle/fein.py',encoding='utf8').read(); exec(q[:q.index('def schraube(')])
CHROM,GELB,SCHW,DIA=hx('AEB6BE'),hx('D9A32B'),hx('26282C'),hx('BFE9F2')
def stiel(m,l,c=HOLZ,r=.022): m.stab((0,0,-.12),(0,0,l),r,c,12)
def griffD(m,c): # Spatengriff
    m.stab((0,-.075,-.21),(0,.075,-.21),.017,c,10); [m.stab((0,s*.075,-.21),(0,s*.012,-.11),.013,c,8) for s in(-1,1)]
def blatt(m,w,h,z0,col,spitz=.85,ax='Z',x0=0,woelb=.05):
    b=bmesh.new(); bmesh.ops.create_grid(b,x_segments=8,y_segments=10,size=.5)
    for v in b.verts:
        y,z=v.co.x,v.co.y+.5; ww=w*(1 if z<.55 else (1-((z-.55)/.45)**2*spitz)); v.co=Vector((woelb*(4*y*y)+.04*z,y*ww,z*h))
    bmesh.ops.solidify(b,geom=b.faces[:],thickness=.012); T=Matrix.Translation((x0,0,z0)) if ax=='Z' else Matrix.Translation((x0,0,z0))@Matrix.Rotation(pi/2,4,'Y'); m.add(b,col,0,T@Matrix.Rotation(pi,4,'Z')) # Blatt allein um Stielachse drehen: Schaufelmulde zeigt zum Spieler / vorwaerts nach oben
# Schaufeln
m=M(); stiel(m,.60,hx('6E4526')); griffD(m,SCHW); m.zyl((0,0,.58),.031,.16,EISEN,seg=14); blatt(m,.29,.35,.64,CHROM); fertig('SM_Z_S1',m)
m=M(); stiel(m,.58,LACKR); griffD(m,SCHW); m.zyl((0,0,.10),.030,.16,SCHW,seg=14); m.zyl((0,0,.57),.034,.18,EISEN,seg=14); blatt(m,.36,.40,.64,CHROM,.45,woelb=.08); [m.stab((-.012,s*.11,.66),(-.05,s*.10,.98),.007,EISEN,6) for s in(-1,1)]; fertig('SM_Z_S2',m)
def koerper(m,col,l=.36,r=.062): # Gehaeuse mit Pistolengriff im Ursprung und vorderem Haltegriff
    m.zyl((0,0,0),.032,.17,SCHW,seg=16); m.box((.036,0,.045),(.02,.018,.05),LACKR,.005); m.zyl((.05,0,.13),r,l,col,'X',seg=24,bev=.018)
    for x in(-.09,.02,.13): m.ring((x,0,.13),r+.002,.009,EISEN,'X',seg=24)
    for i in range(5): m.box((-.02+i*.022,r*.98,.13),(.010,.012,.05),SCHW,.002); m.box((-.02+i*.022,-r*.98,.13),(.010,.012,.05),SCHW,.002)
    m.zyl((.05+l/2+.03,0,.13),r*.72,.08,EISEN2,'X',seg=20,bev=.008); m.stab((.22,0,.08),(.22,0,-.06),.018,SCHW,12)
def schlauch(m,c=SCHW): P=[(-.12,0,.12),(-.20,0,.08),(-.26,.01,-.02),(-.28,.02,-.18)]; [m.stab(a,b,.016,c,10) for a,b in zip(P,P[1:])]; [m.ball(p,.0165,c,sub=2) for p in P]
m=M(); koerper(m,GELB); schlauch(m); m.zyl((.38,0,.13),.022,.16,CHROM,'X',seg=14); m.box((.47,0,.13),(.05,.09,.03),EISEN,.008); blatt(m,.20,.30,.13,CHROM,.3,'X',.48,.02); fertig('SM_Z_S3',m)
m=M(); koerper(m,LACKR,.34,.075); m.box((-.06,0,.235),(.16,.10,.07),SCHW,.015); m.zyl((-.10,.06,.24),.018,.07,CHROM,'Y',seg=12); m.zyl((.33,0,.13),.03,.10,CHROM,'X',seg=16)
for s in(-1,1): m.zyl((.44,s*.055,.13),.085,.018,EISEN,'Y',seg=24); m.zyl((.44,s*.055,.13),.03,.03,GELB,'Y',seg=16)
for i in range(10): a=i*2*pi/10; m.box((.44+cos(a)*.10,0,.13+sin(a)*.10),(.075,.14,.014),CHROM,.003,(0,-a,0))
fertig('SM_Z_S4',m)
# Hacken und Bohrer
m=M(); stiel(m,.66,LACKR); m.zyl((0,0,-.04),.029,.15,SCHW,seg=14); m.box((0,0,.66),(.10,.075,.12),EISEN,.014); m.box((0,0,.725),(.05,.05,.03),GELB,.006)
for s in(-1,1):
    P=[Vector((s*x,0,.72-.05*(x/.34)**2*2.4)) for x in(.03,.12,.21,.30,.40)]; [m.stab(a,c,.036-.0075*i,CHROM if i>1 else EISEN2,12) for i,(a,c) in enumerate(zip(P,P[1:]))]
fertig('SM_Z_P1',m)
m=M(); koerper(m,TUERKIS); schlauch(m); m.zyl((.36,0,.13),.024,.10,CHROM,'X',seg=14); m.stab((.38,0,.13),(.60,0,.13),.017,EISEN2,10); b=bmesh.new(); bmesh.ops.create_cone(b,cap_ends=True,segments=8,radius1=.022,radius2=.002,depth=.12); m.add(b,CHROM,0,Matrix.Translation((.65,0,.13))@Matrix.Rotation(pi/2,4,'Y')); fertig('SM_Z_P2',m)
def bohrer(m,x,l,r,c,spitze): # Bohrstange mit Wendel und Kopf
    m.stab((x,0,.13),(x+l,0,.13),r*.45,c,12); n=40; P=[Vector((x+l*i/n,cos(i*.95)*r*.62,.13+sin(i*.95)*r*.62)) for i in range(n+1)]; [m.stab(a,b_,r*.20,c,6) for a,b_ in zip(P,P[1:])]
    m.zyl((x+l+.02,0,.13),r,.05,EISEN,'X',seg=18,bev=.006); [m.ball((x+l+.05,cos(k*pi/3)*r*.62,.13+sin(k*pi/3)*r*.62),r*.27,spitze,sub=1) for k in range(6)]; m.ball((x+l+.06,0,.13),r*.32,spitze,sub=1)
m=M(); koerper(m,hx('C9642C'),.38,.068); schlauch(m); bohrer(m,.33,.26,.045,EISEN2,CHROM); fertig('SM_Z_P3',m)
m=M(); koerper(m,LACKB,.40,.078); m.box((-.05,0,.235),(.18,.11,.07),SCHW,.016); m.ball((.05,0,.275),.016,hx('66E07A'),mat=1,sub=2); m.ring((.27,0,.13),.062,.010,GELB,'X',seg=24); bohrer(m,.36,.28,.060,CHROM,DIA); fertig('SM_Z_P4',m)
q0=open('D:/BuildTheEiffel/Modelle/modelle.py',encoding='utf8').read(); i=q0.index('# ---------------------------------------------------------------- Ausgabe'); j=q0.index("print('FARBE'"); exec(q0[i:j]); print('GERAETE',{o.name:sum(len(p.vertices)-2 for p in o.data.polygons) for o in L})
k=q0.index('# Uebersicht'); e=q0.index("blatt('blatt_maschinen.png'"); exec(q0[k:e]); s.show_shadows=False; sc.view_settings.exposure=1; N={o.name:o for o in L}
q=open('D:/BuildTheEiffel/Modelle/vorort.py',encoding='utf8').read(); q=q[q.index('for o in sc.objects:\n'):]; q=q[:q.index("ansicht('blatt_ente.png'")]; exec(q)
ansicht('blatt_grabzeug.png',[(f'Z_{n}',(0,-(i%4)*.62,-(i//4)*1.0)) for i,n in enumerate(['S1','S2','P1','S3','S4','P2','P3','P4'])],(.5,-1,.25))
sc.render.resolution_x=sc.render.resolution_y=256; sc.render.film_transparent=True; ansicht('bilder/B_G11.png',[('Z_S2',(0,0,0),(0,.6,0))],(.5,-1,.35)); ansicht('bilder/B_G12.png',[('Z_P3',(0,0,0),(0,.45,0))],(.4,-1,.35)); print('FERTIG')
