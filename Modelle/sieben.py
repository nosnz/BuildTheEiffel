# 1.7: Anhaenger, Dampfmaschine, Luftschiff mit Kiste, Eroeffnungsband, Bilder. Meter, +X vorn
q=open('D:/BuildTheEiffel/Modelle/vorort.py',encoding='utf8').read(); exec(q[:q.index('# ---------------------------------------------------------------- Haus (franz')])
BL,WS,RT=hx('2A4B9B'),hx('F3F0E8'),hx('D2322D'); KUPF,MESS,OLIV=hx('B96A3C'),hx('D9A93F'),hx('4C5A4A'); LICHT=hx('FFE08A')
m=M() # Anhaenger, Kupplung im Ursprung, Wagen dahinter
m.stab((0,0,.42),(-.75,0,.42),.04,EISEN); m.stab((-.1,0,.42),(-.8,.5,.42),.025,EISEN); m.stab((-.1,0,.42),(-.8,-.5,.42),.025,EISEN); m.ball((0,0,.44),.07,CHROM,sub=2)
m.box((-1.7,0,.50),(1.95,1.34,.08),HOLZ,.012)
for s in(-1,1):
    for i in range(3): m.box((-1.7,s*.67,.64+i*.17),(1.95,.045,.145),misch(HOLZ,DUNKEL,.05*i),.012)
    for x in(-.76,-1.7,-2.64): m.box((x,s*.70,.79),(.07,.03,.56),EISEN,.006)
    m.ring((-1.7,s*.80,.31),.25,.06,GUMMI,'Y',flach=1.1,seg=30); m.zyl((-1.7,s*.80,.31),.20,.07,CREME,'Y',seg=22); m.zyl((-1.7,s*.845,.31),.07,.03,CHROM,'Y',seg=14)
    m.box((-2.70,s*.55,.60),(.03,.10,.12),hx('D8322A'),.01); m.box((-1.7,s*.80,.62),(.78,.20,.03),EISEN2 if 'EISEN2' in globals() else EISEN,.01)
for i in range(3): m.box((-.74,0,.64+i*.17),(.045,1.34,.145),misch(HOLZ,DUNKEL,.05*i),.012)
m.box((-2.67,0,.64),(.045,1.34,.145),HOLZ,.012); m.stab((-1.7,-.8,.31),(-1.7,.8,.31),.035,EISEN); fertig('SM_G_VHaenger',m)
m=M() # Dampfmaschine auf einem Feld von 2 m
m.box((0,0,.10),(1.86,1.86,.20),hx('8E8A82'),.03); m.zyl((-.30,.10,.98),.50,1.40,OLIV,seg=36); [m.zyl((-.30,.10,z),.525,.06,MESS,seg=36) for z in(.42,.98,1.54)]; m.dreh([(.50,1.68),(.46,1.80),(.30,1.92),(.17,1.96),(.17,2.5),(.24,2.62),(.24,2.72),(.14,2.72),(.14,2.4)],DUNKEL,28,c=(-.30,.10,0))
for z in(.42,.98,1.54): [m.ball((-.30+cos(a)*.535,.10+sin(a)*.535,z),.018,KUPF,sub=1) for a in[i*pi/12 for i in range(24)]]
m.box((-.30,-.40,.62),(.44,.12,.34),EISEN,.03); m.box((-.30,-.465,.62),(.30,.03,.20),hx('FF9A3C'),.02,mat=1); [m.box((-.30,-.485,.55+i*.07),(.32,.02,.018),EISEN,0) for i in range(3)]
m.zyl((.12,-.28,1.30),.09,.05,WS,'Y',seg=20); m.ring((.12,-.31,1.30),.09,.012,MESS,'Y',seg=20); m.stab((.12,-.32,1.30),(.16,-.32,1.35),.008,RT)
m.box((.52,.10,.42),(.60,.36,.44),KUPF,.04); m.zyl((.44,.10,.80),.15,.52,MESS,'X',seg=24); m.stab((.70,.10,.80),(.92,.10,.80),.03,CHROM); m.stab((-.02,.10,1.62),(.36,.10,1.40),.045,KUPF); m.stab((.36,.10,1.40),(.36,.10,.92),.045,KUPF); m.stab((.62,-.72,.80),(.62,.82,.80),.045,EISEN); [m.box((.62,s,.50),(.16,.10,.60),EISEN,.02) for s in(-.42,.52)]
m.stab((-.55,.10,1.88),(-.55,.10,2.12),.025,MESS); m.ball((-.55,.10,2.14),.05,MESS,sub=2); fertig('SM_G_Dampf',m)
m=M(); m.ring((0,0,0),.52,.055,RT,'Y',seg=44); m.zyl((0,0,0),.10,.16,MESS,'Y',seg=18); [m.stab((0,0,0),(cos(a)*.50,0,sin(a)*.50),.03,RT) for a in[i*pi/3 for i in range(6)]]; fertig('SM_G_DampfRad',m)
m=M() # Luftschiff, 26 m
def huelle(p):
    a=math.atan2(p.y,p.z); k=int((a/(2*pi)+.5)*24); return WS if abs(p.x)<.62 else (BL if p.x>0 else RT)
m.ball((0,0,0),1,huelle,(13,3.6,3.6),5); [m.ring((x,0,0),3.6*math.sqrt(max(0,1-(x/13)**2))+.02,.05,MESS,'X',seg=60) for x in(-10.5,-8,-4,0,4,8,10.5)]
for r in((0,0,0),(pi/2,0,0)):
    for s in(-1,1): m.box((-11.3,0,0) if False else (-11.2,s*2.3*cos(r[0]),s*2.3*sin(r[0])),(2.8,2.9,.14),RT,.05,r)
m.box((1.2,0,-4.5),(5.6,1.7,1.4),HOLZ,.25); m.box((1.2,0,-3.72),(5.9,1.9,.16),MESS,.05); [m.box((-.9+i*1.05,s*.87,-4.35),(.72,.04,.55),hx('FFE9B0'),.03,mat=1) for i in range(5) for s in(-1,1)]; m.box((4.0,0,-4.35),(.05,1.1,.55),hx('FFE9B0'),.02,mat=1)
for x in(-1,3.4):
    for s in(-1,1): m.stab((x,s*.8,-3.7),(x*1.3,s*1.5,-3.05),.05,EISEN)
for s in(-1,1): m.stab((-1,s*.9,-4.3),(-1.4,s*2.2,-4.0),.07,EISEN); m.zyl((-1.5,s*2.3,-4.0),.32,1.3,KUPF,'X',seg=22); m.ring((-2.3,s*2.3,-4.0),.8,.03,MESS,'X',seg=30); [m.box((-2.3,s*2.3,-4.0),(.05,.16,1.5),HOLZ,.02,(a,0,0)) for a in(.3,.3+pi/2)]
fertig('SM_G_Luftschiff',m)
m=M(); m.box((0,0,.55),(1.1,1.1,1.1),HOLZ,.03) # Kiste
for a in range(4): T=Matrix.Rotation(a*pi/2,4,'Z'); m.T=T; m.box((.56,0,.55),(.05,.16,1.35),hx('8A5A30'),.01,(pi/4,0,0)); [m.box((.565,0,z),(.06,1.16,.14),hx('8A5A30'),.012) for z in(.08,1.02)]; [m.box((.565,s*.52,.55),(.06,.13,1.1),hx('8A5A30'),.012) for s in(-1,1)]
m.T=Matrix(); m.box((0,0,1.115),(1.16,.2,.03),RT,.005); m.box((0,0,1.12),(.2,1.16,.03),RT,.005); fertig('SM_G_Kiste',m)
m=M(); b=bmesh.new(); n=24; Rn=[[b.verts.new((r*cos(i*2*pi/n),r*sin(i*2*pi/n),z)) for i in range(n)] for r,z in((2.1,3.0),(1.95,3.55),(1.55,4.05),(.95,4.38),(.2,4.5))]
for j in range(4):
    for i in range(n): b.faces.new((Rn[j][i],Rn[j][(i+1)%n],Rn[j+1][(i+1)%n],Rn[j+1][i]))
bmesh.ops.solidify(b,geom=b.faces[:],thickness=.04); m.add(b,lambda p:(BL,WS,RT)[int((math.atan2(p.y,p.x)/(2*pi)+.5)*12-1e-4)%3],0,None,60); [m.stab((cos(a)*.5,sin(a)*.5,1.1),(cos(a)*2.08,sin(a)*2.08,3.0),.014,CREME,5) for a in[i*pi/4+.39 for i in range(8)]]; fertig('SM_G_Schirm',m)
m=M() # Pfosten mit Fahnen und Blumen, das Band spannt entlang Y
for s in(-1,1):
    y=s*4; m.zyl((0,y,.06),.34,.12,hx('8E8A82'),seg=24); m.zyl((0,y,.85),.055,1.6,MESS,seg=16); m.ball((0,y,1.70),.10,MESS,sub=3); m.stab((0,y,1.6),(0,y,4.2),.03,HOLZ); m.ball((0,y,4.22),.06,MESS,sub=2)
    for i,c in enumerate((BL,WS,RT)): m.box((0,y+s*(.24+i*.42),3.72),(.03,.42,.80),c,.004,(0,0,.10*(i-1)))
    for i in range(26): a=rnd(0,2*pi); r=rnd(.05,.34); m.ball((cos(a)*r,y+sin(a)*r,rnd(.16,.42)),rnd(.05,.10),random.choice([RT,WS,BL,hx('4E8A3A'),hx('4E8A3A'),hx('F2C230')]),sub=1)
fertig('SM_G_Feier',m)
m=M(); K=24 # haengendes Band mit Schleife
for i in range(K): y0,y1=-4+8*i/K,-4+8*(i+1)/K; z=lambda y:1.28+.22*(y/4)**2; m.box((0,(y0+y1)/2,(z(y0)+z(y1))/2),(.02,8/K+.02,.26),RT,.004,(math.atan2(z(y1)-z(y0),y1-y0),0,0))
for s in(-1,1): m.ring((.03,s*.30,1.38),.21,.07,RT,'X',flach=1,seg=24,rot=(s*.35,0,0)); m.box((.03,s*.20,.96),(.02,.17,.62),RT,.004,(s*.28,0,0))
m.ball((.05,0,1.32),.13,hx('B8241F'),sub=3); fertig('SM_G_FeierBand',m)
q0=open('D:/BuildTheEiffel/Modelle/modelle.py',encoding='utf8').read(); i=q0.index('# ---------------------------------------------------------------- Ausgabe'); j=q0.index("print('FARBE'"); exec(q0[i:j]); print('GERAETE',{o.name:sum(len(p.vertices)-2 for p in o.data.polygons) for o in L})
bpy.ops.import_scene.fbx(filepath=OUT+'SM_G_VEnte.fbx',colors_type='SRGB') ; E=[o for o in bpy.context.selected_objects if o.type=='MESH'][0]; E.data.transform(E.matrix_world); E.matrix_world=Matrix(); E.name='SM_G_VEnte'; L.append(E)
E.data.color_attributes.render_color_index=0
k=q0.index('# Uebersicht'); e=q0.index("blatt('blatt_maschinen.png'"); exec(q0[k:e]); s.show_shadows=False; sc.view_settings.exposure=1; N={o.name:o for o in L}
q=open('D:/BuildTheEiffel/Modelle/vorort.py',encoding='utf8').read(); q=q[q.index('for o in sc.objects:\n'):]; q=q[:q.index("ansicht('blatt_ente.png'")]; exec(q)
ansicht('blatt_sieben.png',[('G_VHaenger',(3,0,0)),('G_Dampf',(3,5,0)),('G_DampfRad',(3.62,4.3,.8)),('G_Kiste',(3,8.5,0)),('G_Schirm',(3,8.5,0)),('G_Feier',(-2,18,0)),('G_FeierBand',(-2,18,0))],(1,-.35,.4)); ansicht('blatt_schiff.png',[('G_Luftschiff',(0,0,0))],(.6,-1,.1))
sc.render.resolution_x=sc.render.resolution_y=256; sc.render.film_transparent=True
ansicht('bilder/B_G9.png',[('G_VEnte',(0,0,0)),('G_VHaenger',(-1.95,0,0))],(.8,-1,.55)); ansicht('bilder/B_B4.png',[('G_Dampf',(0,0,0)),('G_DampfRad',(.62,-.66,.8))],(.8,-1,.55))
m=M(); m.box((0,0,.3),(.9,.5,.5),EISEN,.05); [m.zyl((x,s*.42,.42),.17,.42,CHROM,'Y',seg=22) for x in(0,) for s in(-1,1)]; [m.zyl((0,s*(.28+i*.07),.42),.24,.025,STAHL,'Y',seg=26,bev=0) for s in(-1,1) for i in range(6)]; m.zyl((.55,0,.40),.30,.05,RT,'X',seg=26); [m.box((.59,0,.40),(.02,.10,.52),WS,.01,(a,0,0)) for a in(0,pi/3,2*pi/3)]; m.zyl((-.1,0,.66),.13,.26,MESS,seg=20); fertig('SM_X0',m)
m=M(); m.dreh([(0,0),(.42,0),(.42,.75),(.46,.78),(.40,.80),(.38,.70),(0,.70)],STAHL,32); m.zyl((0,0,.69),.38,.03,hx('E0483A'),seg=30,bev=0); m.box((0,-.425,.36),(.5,.02,.34),WS,.01); [m.box((-.16+i*.16,-.44,.36),(.14,.02,.24),c,.01) for i,c in enumerate((BL,MESS,hx('3E9A5A')))]; m.stab((.15,.1,.72),(.62,.1,1.35),.035,HOLZ); m.box((.10,.1,.70),(.12,.20,.26),CREME,.03,(0,.63,0)); fertig('SM_X1',m)
for n in('SM_X0','SM_X1'): N[n]=bpy.data.objects[n]; N[n].hide_render=True
ansicht('bilder/B_G8.png',[('X0',(0,0,0))],(.8,-1,.55)); ansicht('bilder/B_G10.png',[('X1',(0,0,0))],(.6,-1,.55)); print('FERTIG')
