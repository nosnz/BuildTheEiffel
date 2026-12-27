# 1.8: was die Welt fuellt. Baustelle, Vorort, Strassen. Meter, +X vorn
q=open('D:/BuildTheEiffel/Modelle/vorort.py',encoding='utf8').read(); exec(q[:q.index('# ---------------------------------------------------------------- Haus (franz')])
random.seed(88); BL,WS,RT=hx('2A4B9B'),hx('F3F0E8'),hx('C8352C'); MESS=hx('C9973B'); GE=hx('E8B030'); GR=hx('3E7A3A'); GR2=hx('5C9A45'); ERDE=hx('5A3A24'); ST=hx('8A8C8C'); BR=hx('8E8A82'); TAU=hx('C9A56A'); ROST=hx('7A4A34'); PG=hx('2E5A46'); ZK=hx('8D949A')
def brett(m,c,g,rot=(0,0,0)): m.box(c,g,misch(HOLZ,HOLZ2,random.random()),.008,rot)
def rad(m,c,r,b=.07,sp=8,col=HOLZ): m.ring(c,r,b/2,DUNKEL,'Y',seg=28); m.zyl(c,r*.2,b*1.6,EISEN,'Y',seg=14); [m.stab(c,(c[0]+cos(a)*r,c[1],c[2]+sin(a)*r),.022,col,6) for a in[i*2*pi/sp for i in range(sp)]]
m=M(); fels(m,(0,0,0),.85,ERDE,sk=(1,.9,.6),sub=2); [fels(m,(rnd(-.6,.6),rnd(-.5,.5),rnd(.1,.4)),rnd(.2,.35),misch(ERDE,hx('7A5638'),random.random()),sub=1) for i in range(7)]; fertig('SM_G_Klumpen',m)
# ---- Baustelle
m=M() # Bauwagen mit runden Dach, Treppe und Ofenrohr
for s in(-1,1):
    for x in(-1.55,1.55): rad(m,(x,s*1.0,.42),.40)
m.box((0,0,.72),(4.6,2.1,.16),EISEN,.03)
for i in range(23):
    x=-2.2+i*.2
    for s in(-1,1): m.box((x,s*1.05,1.82),(.19,.06,2.1),misch(PG,hx('3F7A5F'),random.random()),.01)
for i in range(11): [m.box((s*2.3,-1.0+i*.2,1.82),(.06,.19,2.1),misch(PG,hx('3F7A5F'),random.random()),.01) for s in(-1,1)]
for i in range(9): a=-1.05+i*2.1/8; m.box((0,sin(a)*1.25,2.52+cos(a)*.62),(4.9,.36,.05),ZK,.01,(-a,0,0))
for x in(-1.4,.9): m.box((x,1.09,2.0),(.86,.05,.7),CREME,.015); m.box((x,1.11,2.0),(.74,.04,.58),hx('8FB4C4'),.01); m.box((x,1.13,2.0),(.04,.03,.6),CREME,.005); m.box((x,1.20,1.58),(.8,.18,.14),HOLZ2,.01); [m.ball((x-.32+j*.09,1.22,1.70+rnd(0,.05)),.06,random.choice([RT,GR2,GR2,WS]),sub=1) for j in range(8)]
m.box((-.25,1.09,1.72),(.78,.06,1.8),hx('8A3A2C'),.02); m.ball((.05,1.14,1.7),.035,MESS,sub=2); [m.box((-.25,1.32+i*.22,.62-i*.2),(.8,.24,.05),HOLZ2,.01) for i in range(3)]; [m.stab((-.25+s*.38,1.1,.72),(-.25+s*.38,1.9,.05),.03,EISEN) for s in(-1,1)]
m.zyl((1.6,-.4,3.35),.09,.7,EISEN,seg=14); m.zyl((1.6,-.4,3.72),.15,.06,EISEN,seg=14); m.box((2.36,0,2.1),(.04,.9,.5),WS,.01); m.box((2.385,0,2.1),(.02,.7,.08),RT,.005); fertig('SM_G_LWagen',m)
def ibalken(m,c,l,h=.26,col=ROST,ax='X'):
    d=(lambda a,b,e:(a,b,e)) if ax=='X' else (lambda a,b,e:(b,a,e)); m.box(c,d(l,.035,h),col,.004); [m.box((c[0],c[1],c[2]+s*h/2),d(l,.18,.03),col,.004) for s in(-1,1)]
m=M() # Traegerstapel auf Kanthoelzern
for l in range(4):
    [m.box((x,0,.07+l*.42),(.14,1.9,.12),HOLZ2,.01) for x in(-1.9,0,1.9)]
    for j in range(6-l): ibalken(m,(rnd(-.12,.12),(j-(5-l)/2)*.29,.28+l*.42),5.2,.27,misch(ROST,hx('5E4034'),random.random()))
fertig('SM_G_LTraeger',m)
m=M() # Bleche
for k,(x,y,n) in enumerate(((0,0,11),(1.75,.1,6))):
    [m.box((x,y+s*.5,.06),(1.5,.12,.12),HOLZ2,.01) for s in(-1,1)]
    for i in range(n): m.box((x+rnd(-.04,.04),y+rnd(-.04,.04),.145+i*.05),(1.55,1.45,.032),misch(ZK,ROST,random.random()*.6),.004,(0,0,rnd(-.03,.03)))
m.stab((-.95,-.4,.0),(-.75,-.4,1.5),.03,EISEN); fertig('SM_G_LBleche',m)
def fass(m,c,col=HOLZ2,r=.32,h=.86):
    x,y,z=c; m.dreh([(0,0),(r*.86,0),(r*.96,h*.22),(r,h*.5),(r*.96,h*.78),(r*.86,h),(r*.80,h),(r*.80,h-.05),(0,h-.05)],lambda p:misch(col,HOLZ,.5+.5*sin(math.atan2(p.y,p.x)*9)),22,c=(x,y,z)); [m.ring((x,y,z+h*t),r*(.90 if t in(.08,.92) else .985),.014,EISEN,seg=22) for t in(.08,.3,.7,.92)]
m=M(); [fass(m,(x,y,0)) for x,y in((0,0),(.70,.08),(.32,.66),(-.40,.60),(1.05,.72))]
for i in range(26): a=rnd(0,2*pi); r=rnd(0,.2); m.zyl((cos(a)*r,sin(a)*r,.86+rnd(0,.05)),.03,.07,EISEN2,seg=8,bev=0,rot=(rnd(-1,1),rnd(-1,1),0)); m.ball((cos(a)*r,sin(a)*r,.90+rnd(0,.05)),.038,EISEN2,(1,1,.6),1)
m.T=Matrix.Translation((-.5,-.55,.32))@Matrix.Rotation(pi/2,4,'X')@Matrix.Rotation(.5,4,'Y'); fass(m,(0,0,-.43)); m.T=Matrix(); fertig('SM_G_LFass',m)
def kiste(m,c,g,dr=0):
    m.T=Matrix.Translation(c)@Matrix.Rotation(dr,4,'Z'); x,y,z=g; m.box((0,0,z/2),(x-.04,y-.04,z-.04),HOLZ2,.01)
    for s in(-1,1): [brett(m,(0,s*y/2,(i+.5)*z/4),(x,.03,z/4-.02)) for i in range(4)]; [brett(m,(s*x/2,0,(i+.5)*z/4),(.03,y,z/4-.02)) for i in range(4)]; [m.box((sx*(x/2-.05),s*(y/2+.025),z/2),(.09,.03,z),HOLZ,.006) for sx in(-1,1)]
    [brett(m,(0,(i-1.5)*y/4,z),(x+.02,y/4-.015,.03)) for i in range(4)]; m.T=Matrix()
m=M(); kiste(m,(0,0,0),(1.1,.9,.8)); kiste(m,(1.2,.15,0),(.9,.9,.7),.2); kiste(m,(.3,.05,.82),(.8,.7,.6),-.25); kiste(m,(.1,-1.1,0),(.7,.6,.5),.5); m.box((1.2,.15,.76),(.5,.3,.05),RT,.01,(0,0,.2)); fertig('SM_G_LKisten',m)
m=M() # Kabeltrommel
for s in(-1,1):
    m.zyl((0,s*.42,.75),.75,.07,HOLZ,'Y',seg=34); [m.zyl((cos(a)*.6,s*.47,.75+sin(a)*.6),.025,.03,EISEN,'Y',seg=8,bev=0) for a in[i*pi/4 for i in range(8)]]; [m.box((0,s*.465,.75),(1.42,.02,.12),HOLZ2,.004,(0,a,0)) for a in(.4,.4+pi/2)]
m.zyl((0,0,.75),.42,.76,HOLZ2,'Y',seg=24); [m.ring((0,-.33+i*.066,.75),.48+.03*(i%2),.036,DUNKEL,'Y',seg=30) for i in range(11)]; [m.box((x,0,.05),(.12,1.0,.12),HOLZ2,.02,(0,.6*(1 if x<0 else -1),0)) for x in(-.45,.45)]; fertig('SM_G_LTrommel',m)
m=M() # Holzgeruest mit zwei Buehnen, Leiter und Plane
for x in(-1.6,0,1.6):
    for y in(-.6,.6): m.stab((x,y,0),(x,y,4.6),.055,HOLZ2,10); m.box((x,y,.03),(.3,.3,.06),HOLZ2,.01)
    [m.stab((x,-.75,z),(x,.75,z),.045,HOLZ,8) for z in(1.9,3.8)]
for y in(-.6,.6): [m.stab((-1.85,y,z),(1.85,y,z),.045,HOLZ,8) for z in(1.85,3.75,4.5)]; [m.stab((s*1.6,y*1.06,.2),(0,y*1.06,1.8),.035,HOLZ,8) for s in(-1,1)]
for z in(1.98,3.88): [brett(m,(rnd(-.05,.05),-.5+i*.25,z),(3.6,.23,.04)) for i in range(5)]
[m.stab((1.05+s*.2,.95,0),(1.05+s*.2,.62,4.2),.028,HOLZ,8) for s in(-1,1)]; [m.stab((.85,.95-.33*t,4.2*t),(1.25,.95-.33*t,4.2*t),.02,HOLZ,6) for t in[i/13 for i in range(1,13)]]
m.zyl((-1.1,0,2.13),.14,.26,ZK,seg=16); m.box((-.4,.2,2.08),(.5,.2,.14),RT,.02); fertig('SM_G_LGeruest',m)
m=M() # Bauzaun, 3 m entlang Y
for y in(-1.45,1.45): m.box((0,y,.55),(.08,.08,1.1),HOLZ2,.01); m.box((0,y,.05),(.6,.12,.1),HOLZ2,.02)
for z in(.42,.90): [m.box((.05,-1.5+(i+.5)*.375,z),(.035,.375,.2),RT if i%2 else WS,.002) for i in range(8)]
fertig('SM_G_LZaun',m)
m=M() # Lichtmast
m.box((0,0,.12),(.9,.9,.24),BR,.03); m.stab((0,0,.2),(0,0,6.2),.075,EISEN,12); m.box((0,0,6.2),(.1,1.5,.1),EISEN,.01); [m.dreh([(.04,.22),(.10,.20),(.26,0),(.24,0),(.08,.17),(0,.18)],PG,22,c=(.12,y,5.86)) for y in(-.6,.6)]; [m.ball((.12,y,5.92),.09,hx('FFE9B0'),mat=1,sub=2) for y in(-.6,.6)]; [m.stab((s*.4,0,.25),(0,0,1.4),.03,EISEN) for s in(-1,1)]; m.box((.1,0,1.3),(.12,.3,.4),GE,.02); fertig('SM_G_LMast',m)
def sack(m,c,dr,col=TAU): m.ball(c,.36,col,(1,.62,.36),3,rot=(0,0,dr)); x,y,z=c; m.ball((x+cos(dr)*.37,y+sin(dr)*.37,z),.05,col,(1,1.4,.8),1)
m=M(); [brett(m,(0,-.5+i*.25,.13),(1.3,.2,.03)) for i in range(5)]; [m.box((x,0,.06),(.1,1.2,.1),HOLZ2,.01) for x in(-.55,0,.55)]
for l in range(4): [sack(m,((-.32 if l%2 else -.3)+(i%2)*.62+rnd(-.03,.03),-.4+(i//2)*.4+rnd(-.02,.02),.25+l*.2),(pi/2 if l%2 else 0)*0+rnd(-.1,.1)+(pi if i%2==0 else 0),misch(TAU,hx('E0CDA0'),random.random())) for i in range(6-l)]
fertig('SM_G_LSaecke',m)
m=M() # Bauplan-Tafel mit Turmzeichnung
for y in(-.85,.85): m.stab((0,y,0),(0,y,2.3),.05,HOLZ2); m.stab((-.7,y,0),(0,y,1.6),.035,HOLZ2)
m.box((.04,0,1.55),(.05,1.9,1.4),HOLZ,.015); m.box((.075,0,1.55),(.015,1.7,1.24),hx('2E5C8E'),.004)
P=[(.42,1.0),(.27,1.28),(.16,1.5),(.08,1.8),(.03,2.1)]; W2=hx('DCE8F2')
for s in(-1,1): [m.stab((.09,s*a[0]-.3,a[1]),(.09,s*b[0]-.3,b[1]),.010,W2,6) for a,b in zip(P,P[1:])]
[m.stab((.09,-a[0]-.3,a[1]),(.09,a[0]-.3,a[1]),.008,W2,6) for a in P]; [m.stab((.09,-a[0]-.3,a[1]),(.09,b[0]-.3,b[1]),.005,W2,5) for a,b in zip(P,P[1:])]; [m.box((.09,.48,2.05-i*.13),(.008,rnd(.3,.6),.025),W2,0) for i in range(8)]; m.box((0,0,2.36),(.6,2.2,.05),PG,.01,(0,.2,0)); fertig('SM_G_LPlan',m)
m=M() # Pausentisch: Baguette, Kaese, Kaffeekanne, Hocker
[brett(m,(0,-.3+i*.2,.76),(1.7,.19,.04)) for i in range(4)]; [m.stab((sx*.7,-.35,0),(sx*.7,.35,.74),.03,HOLZ2) for sx in(-1,1)]; [m.stab((sx*.7,.35,0),(sx*.7,-.35,.74),.03,HOLZ2) for sx in(-1,1)]
m.ball((-.35,.05,.82),.30,hx('C98A3E'),(1,.17,.15),3,rot=(0,0,.4)); m.ball((-.30,-.14,.82),.28,hx('BD7C34'),(1,.18,.16),3,rot=(0,0,.2)); m.zyl((.12,.12,.81),.13,.07,hx('F2D98A'),seg=20); m.dreh([(0,0),(.10,0),(.09,.16),(.06,.20),(0,.21)],RT,18,c=(.45,-.05,.78)); m.stab((.53,-.05,.86),(.62,-.05,.95),.015,RT); [m.zyl((x,y,.82),.035,.07,WS,seg=12) for x,y in((.3,.2),(.62,.15),(0,-.2))]; m.box((-.65,.18,.81),(.3,.2,.02),hx('E8E2D0'),0,(0,0,.3))
for x,y in((-.5,.85),(.5,.9),(0,-.85),(.9,-.6)): m.zyl((x,y,.44),.18,.05,HOLZ,seg=18); [m.stab((x+cos(a)*.11,y+sin(a)*.11,.43),(x+cos(a)*.17,y+sin(a)*.17,0),.02,HOLZ2,6) for a in(.5,2.6,4.7)]
fertig('SM_G_LPause',m)
m=M() # Rohre
for l in range(3): [(m.ring((s*1.9,(j-(4-l)/2)*.42,.22+l*.36),.18,.025,ZK,'X',seg=22),) for j in range(5-l) for s in(-1,1)]; [m.zyl((0,(j-(4-l)/2)*.42,.22+l*.36),.195,3.8,misch(ZK,ROST,random.random()*.7),'X',seg=22,bev=0) for j in range(5-l)]; 
[m.box((x,s*1.08,.14),(.12,.12,.28),HOLZ2,.01) for x in(-1.3,1.3) for s in(-1,1)]; fertig('SM_G_LRohre',m)
m=M() # Schubkarre, Schaufeln, Eimer
rad(m,(.62,0,.22),.20,.06,6); m.box((-.05,0,.52),(.95,.62,.05),PG,.02); [m.box((-.05,s*.33,.65),(.98,.04,.3),PG,.015,(s*-.25,0,0)) for s in(-1,1)]; m.box((.46,0,.65),(.04,.66,.3),PG,.015,(0,.3,0)); [m.stab((.62,s*.10,.22),(-1.15,s*.28,.62),.025,HOLZ) for s in(-1,1)]; [m.stab((-.4,s*.24,.5),(-.45,s*.26,0),.025,EISEN) for s in(-1,1)]
[fels(m,(rnd(-.4,.35),rnd(-.2,.2),rnd(.58,.75)),rnd(.10,.17),BR,sub=1) for i in range(14)]; m.dreh([(0,0),(.13,0),(.17,.28),(.155,.28),(.12,.03),(0,.03)],ZK,18,c=(-.6,.9,0)); m.stab((-.2,.75,.0),(.1,1.0,1.25),.02,HOLZ); fertig('SM_G_LKarre',m)
m=M(); n=16 # Sandhaufen mit Schaufel
b=bmesh.new(); bmesh.ops.create_grid(b,x_segments=22,y_segments=22,size=1.7)
for v in b.verts: r=math.hypot(v.co.x,v.co.y*1.15); v.co.z=max(-.05,1.05*max(0,1-r/1.6)**1.15+.09*noise.noise(v.co*2.2)*max(0,1-r/1.7)*2)
m.add(b,hx('CDB27A'),0,None,80); m.stab((.3,.2,.4),(.75,.5,1.6),.022,HOLZ); m.box((.28,.18,.36),(.05,.22,.3),EISEN2,.01,(0,.35,.5)); fertig('SM_G_LSand',m)
m=M() # Ziegelstapel
for l in range(8):
    for i in range(5):
        for j in range(4):
            if l>5 and (i+j+l)%3==0: continue
            m.box(((i-2)*.235+(.0 if l%2 else .02),(j-1.5)*.125*1.9,.10+l*.075),(.225,.225,.068),misch(hx('A8492F'),hx('8C3B27'),random.random()),.006)
m.box((0,0,.03),(1.3,1.05,.06),HOLZ2,.01); fertig('SM_G_LZiegel',m)
# ---- Vorort
m=M() # Gemuesebeet 3 x 1.6
[m.box((0,s*.8,.12),(3.1,.06,.24),HOLZ2,.01) for s in(-1,1)]; [m.box((s*1.55,0,.12),(.06,1.6,.24),HOLZ2,.01) for s in(-1,1)]; m.box((0,0,.10),(3.0,1.5,.2),ERDE,.02)
for i in range(7): m.ball((-1.3+i*.43,-.5,.27),.15,misch(GR2,hx('9CC45A'),random.random()),(1,1,.75),2); [m.ball((-1.3+i*.43+cos(a)*.13,-.5+sin(a)*.13,.24),.10,GR2,(1,1,.35),1) for a in(0,1.3,2.5,3.8,5.1)]
for i in range(6): x=-1.25+i*.5; m.stab((x,.05,.1),(x,.05,1.15),.013,HOLZ,6); [m.ball((x+rnd(-.12,.12),.05+rnd(-.12,.12),rnd(.35,1.05)),rnd(.07,.12),GR,sub=1) for k in range(8)]; [m.ball((x+rnd(-.15,.15),.05+rnd(-.17,.17),rnd(.4,.95)),.045,RT,sub=1) for k in range(5)]
for i in range(16): m.stab((-1.4+i*.18,.52,.18),(-1.4+i*.18+rnd(-.08,.08),.52+rnd(-.08,.08),.45),.012,GR2,5)
fertig('SM_G_LBeet',m)
m=M() # Schaukel
for s in(-1,1): m.stab((-.8,s*1.3,0),(0,s*1.15,2.4),.05,RT); m.stab((.8,s*1.3,0),(0,s*1.15,2.4),.05,RT)
m.stab((0,-1.25,2.4),(0,1.25,2.4),.05,RT)
for y in(-.5,.5): [m.stab((0,y+s*.2,2.4),(.12,y+s*.2,.52),.010,EISEN,6) for s in(-1,1)]; m.box((.12,y,.5),(.22,.5,.04),HOLZ,.01)
fertig('SM_G_LSchaukel',m)
def schirm(m,c,h,r,a_,b_): x,y,z=c; m.stab((x,y,z),(x,y,z+h),.028,HOLZ,10); m.dreh([(r,h-.55),(r*.98,h-.52),(r*.6,h-.22),(.05,h),(.04,h-.03),(r*.6,h-.26),(r,h-.57)],lambda p:(a_,b_)[int((math.atan2(p.y,p.x)/(2*pi)+.5)*12-1e-4)%2],36,c=(x,y,z)); m.ball((x,y,z+h+.03),.045,MESS,sub=2)
def stuhl(m,c,dr,col): 
    m.T=Matrix.Translation(c)@Matrix.Rotation(dr,4,'Z'); m.zyl((0,0,.46),.20,.035,col,seg=20); [m.stab((x,y,.45),(x*1.25,y*1.25,0),.014,EISEN,6) for x in(-.14,.14) for y in(-.14,.14)]; m.ring((-.20,0,.72),.16,.014,EISEN,'X',seg=18); [m.stab((-.2,y,.46),(-.2,y,.86),.010,EISEN,6) for y in(-.07,.07)]; m.T=Matrix()
def tisch(m,c,col=WS): x,y,z=c; m.zyl((x,y,.74),.36,.035,col,seg=26); m.ring((x,y,.74),.36,.018,MESS,seg=26); m.stab((x,y,0),(x,y,.74),.028,EISEN); m.zyl((x,y,.02),.20,.04,EISEN,seg=18)
m=M(); tisch(m,(0,0,0)); schirm(m,(0,0,0),2.35,1.35,WS,GE); [stuhl(m,(cos(a)*.75,sin(a)*.75,0),a+pi,WS) for a in(.4,2.5,4.6)]; m.dreh([(0,0),(.07,0),(.08,.15),(.05,.2)],hx('8FC0CC'),14,c=(.14,.1,.76)); fertig('SM_G_LGartentisch',m)
m=M() # Hundehuette samt Hund
m.box((0,0,.35),(1.0,.8,.7),HOLZ,.02); [m.box((0,s*.24,.86),(1.15,.62,.05),RT,.01,(s*-.75,0,0)) for s in(-1,1)]; m.box((.51,0,.30),(.03,.38,.5),DUNKEL,.02); m.box((.53,0,.66),(.03,.4,.1),WS,.01)
F_=hx('B07A45'); m.ball((1.05,.35,.25),.17,F_,(1.4,.9,1),3); m.ball((1.30,.35,.45),.12,F_,(1.05,1,1),3); m.ball((1.41,.35,.42),.06,WS,(1.1,.9,.8),2); m.ball((1.47,.35,.44),.022,DUNKEL,sub=1); [m.ball((1.27,.35+s*.10,.50),.05,HOLZ2,(.6,.5,1.4),2) for s in(-1,1)]; [m.ball((1.39,.35+s*.05,.49),.015,DUNKEL,sub=1) for s in(-1,1)]; [m.stab((x,.35+s*.08,.2),(x+.02,.35+s*.08,.02),.035,F_) for x in(.92,1.2) for s in(-1,1)]; m.stab((.85,.35,.32),(.70,.38,.52),.025,F_); m.ring((1.22,.35,.36),.085,.014,RT,seg=16,rot=(0,.7,0)); fertig('SM_G_LHund',m)
m=M(); [(m.dreh([(0,0),(.22,0),(.25,.72),(.23,.72),(0,.70)],ZK,22,c=(0,y,0)),m.dreh([(.27,.72),(.26,.77),(.12,.84),(0,.85)],EISEN2,22,c=(0,y,0)),m.stab((-.05,y,.86),(.05,y,.86),.02,EISEN),[m.ring((0,y,z),.235+z*.02,.010,EISEN2,seg=22) for z in(.2,.4,.6)]) for y in(-.31,.31)]; fertig('SM_G_LTonne',m)
def fahrrad(m,col):
    for x in(-.52,.52): m.ring((x,0,.34),.32,.018,DUNKEL,'Y',seg=30); m.zyl((x,0,.34),.035,.09,CHROM,'Y',seg=10); [m.stab((x,0,.34),(x+cos(a)*.31,0,.34+sin(a)*.31),.004,CHROM,4) for a in[i*pi/6 for i in range(12)]]
    A,B,C,D=(-.52,0,.34),(-.08,0,.30),(-.20,0,.80),(.38,0,.82); [m.stab(p,r_,.018,col,8) for p,r_ in((A,B),(B,C),(C,D),(D,B),(A,C),((.52,0,.34),D))]; m.stab(D,(.34,0,1.02),.014,CHROM); m.stab((.30,-.26,1.02),(.30,.26,1.02),.014,CHROM); m.ball((-.23,0,.88),.10,HOLZ2,(1.3,.7,.45),2); m.zyl(B,.085,.02,CHROM,'Y',seg=16); m.box((.60,0,.92),(.24,.32,.2),TAU,.03); m.ball((.44,0,.88),.04,hx('FFF0C0'),sub=1)
m=M(); fahrrad(m,hx('2C6E8E')); fertig('SM_G_LRad',m)
m=M() # Strommast aus Holz, Leitung 24 m entlang Y
m.stab((0,0,0),(0,0,7.2),.11,HOLZ2,12); [m.box((0,0,z),(.09,1.5,.1),HOLZ2,.01) for z in(6.3,6.9)]; [m.zyl((0,y,z+.12),.05,.14,WS,seg=10) for y in(-.65,.65) for z in(6.3,6.9)]
for x0,z in((-.12,7.0),(.12,6.4)):
    P=[(x0,24*t,z-1.0*4*t*(1-t)*.75) for t in[i/14 for i in range(15)]]; [m.stab(a,b,.014,DUNKEL,4) for a,b in zip(P,P[1:])]
fertig('SM_G_LStrom',m)
m=M(); m.stab((0,0,0),(0,0,1.7),.04,HOLZ2); m.box((0,0,1.85),(.30,.30,.32),hx('5B86A6'),.01); [m.box((0,s*.11,2.09),(.42,.30,.03),RT,.005,(s*-.7,0,0)) for s in(-1,1)]; m.zyl((.155,0,1.87),.045,.02,DUNKEL,'X',seg=12); m.ball((.24,.0,1.79),.05,hx('4C7BD9'),(1.4,.9,1),2); m.ball((.31,0,1.83),.032,RT,sub=1); fertig('SM_G_LVogel',m)
# ---- Strassen von Paris
m=M() # Zeitungskiosk, gruen, achteckig
m.zyl((0,0,.08),1.35,.16,BR,seg=8,bev=.02); m.zyl((0,0,1.35),1.15,2.4,PG,seg=8,bev=.02); [m.stab((cos(a)*1.17,sin(a)*1.17,.1),(cos(a)*1.17,sin(a)*1.17,2.6),.06,hx('3B6E57')) for a in[i*pi/4+pi/8 for i in range(8)]]
m.dreh([(1.55,2.55),(1.5,2.68),(1.0,2.95),(.75,3.45),(.35,3.75),(.10,3.85),(.06,4.2),(0,4.25)],hx('3B6E57'),32); m.ring((0,0,2.60),1.5,.05,MESS,seg=40); m.ball((0,0,4.28),.10,MESS,sub=2)
m.box((1.12,0,1.75),(.12,.85,.9),hx('F6E3B0'),.02,mat=1); m.box((1.35,0,1.22),(.5,1.0,.06),HOLZ,.02); m.box((1.55,0,2.38),(.9,1.15,.04),RT,.01,(0,.35,0))
for a0 in(pi/4,-pi/4,pi/2,-pi/2,3*pi/4,-3*pi/4): [m.box((cos(a0)*1.10+0*sin(a0),sin(a0)*1.10,z),(.03,.74,.62),random.choice([RT,BL,GE,CREME,hx('7DB0A8')]),.004,(0,0,a0)) for z in(1.0,1.75)]
for i in range(12): m.box((1.35+rnd(-.15,.15),-.42+i*.075,1.27+rnd(0,.02)),(.26,.07,.02),random.choice([WS,CREME,RT,BL,GE]),0,(0,0,rnd(-.1,.1)))
fertig('SM_G_SKiosk',m)
m=M() # Litfasssaeule
m.zyl((0,0,.12),.72,.24,PG,seg=32); m.zyl((0,0,1.6),.60,2.8,CREME,seg=32,bev=0); PL=[hx(x) for x in 'C8352C E8B030 2A6E8E F3F0E8 7A4C8E 3E8A5A E58A3A'.split()]
for i in range(6):
    for z in(.85,2.15): a=i*pi/3+(.3 if z>1 else 0); m.box((cos(a)*.592,sin(a)*.592,z),(.04,.54,1.12),PL[(i*3+int(z*2))%7],.003,(0,0,a)); m.box((cos(a)*.615,sin(a)*.615,z+.25),(.02,.40,.12),WS if (i+int(z))%2 else DUNKEL,0,(0,0,a)); m.ball((cos(a)*.605,sin(a)*.605,z-.12),.17,PL[(i+4)%7],(.25,1,1.1),2,rot=(0,0,a))
m.dreh([(.80,3.0),(.78,3.12),(.55,3.35),(.35,3.75),(.12,3.95),(.05,4.25),(0,4.3)],PG,32); m.ring((0,0,3.02),.74,.05,MESS,seg=34); fertig('SM_G_SSaeule',m)
m=M() # Cafe: drei Tische, Schirme, Tafel
for i,(x,y) in enumerate(((0,-1.9),(.2,0),(0,1.9))): tisch(m,(x,y,0)); [stuhl(m,(x+cos(a)*.72,y+sin(a)*.72,0),a+pi,(RT,CREME)[i%2]) for a in(.5+i,2.9+i)]; m.zyl((x+.1,y,.79),.035,.06,WS,seg=12); m.zyl((x-.1,y+.1,.80),.03,.1,hx('8E2F2F'),seg=12)
schirm(m,(-.55,-.95,0),2.6,1.45,RT,CREME); schirm(m,(-.55,.95,0),2.6,1.45,RT,CREME); [m.box((1.1+s*.12,2.7,.5),(.03,.6,1.0),DUNKEL,.01,(0,s*-.22,0)) for s in(-1,1)]; [m.box((1.29-i*.03*0,2.7,.75-i*.12),(.02,rnd(.25,.45),.03),WS,0,(0,.22,0)) for i in range(4)]; fertig('SM_G_SCafe',m)
m=M(); m.box((0,0,.27),(.52,1.5,.54),BR,.04); m.box((0,0,.52),(.40,1.38,.06),ERDE,.01)
for i in range(40): x,y=rnd(-.2,.2),rnd(-.65,.65); m.ball((x,y,rnd(.58,.82)),rnd(.07,.13),misch(GR,GR2,random.random()),sub=1)
for i in range(34): m.ball((rnd(-.27,.27),rnd(-.7,.7),rnd(.68,.95)),rnd(.035,.06),random.choice([RT,hx('E86FA0'),WS,GE]),sub=1)
fertig('SM_G_SKuebel',m)
m=M() # Marktstand
for x in(-.8,.8):
    for y in(-1.4,1.4): m.stab((x,y,0),(x,y,2.3 if x<0 else 2.0),.04,HOLZ2)
for i in range(10): m.box((.05,-1.6+(i+.5)*.32,2.2),(2.1,.32,.035),WS if i%2 else hx('3E8A5A'),.002,(0,.16,0)); m.box((1.08,-1.6+(i+.5)*.32,1.93),(.03,.32,.24),WS if i%2 else hx('3E8A5A'),.002)
m.box((.2,0,.5),(1.1,2.8,1.0),HOLZ2,.02)
for i in range(5):
    y=-1.1+i*.55; m.box((.3,y,1.08),(.85,.5,.16),HOLZ,.01,(0,.22,0)); c=(RT,hx('E8872E'),hx('8DB83E'),GE,hx('6B3F7A'))[i]; [m.ball((.02+(k%4)*.18,y-.17+(k//4)*.17,1.23-(k%4)*.04),.085,misch(c,WS,rnd(0,.15)),sub=2) for k in range(12)]
fertig('SM_G_SMarkt',m)
m=M(); [m.stab((0,y,0),(0,y,.95),.03,PG) for y in(-1,1)]; [m.ring((0,y,.42),.33,.022,PG,'X',seg=20) for y in(-.6,0,.6)]; m.T=Matrix.Translation((.05,-.5,0))@Matrix.Rotation(.08,4,'X'); fahrrad(m,RT); m.T=Matrix.Translation((.1,.45,0))@Matrix.Rotation(-.08,4,'X')@Matrix.Rotation(.12,4,'Z'); fahrrad(m,hx('3E8A5A')); m.T=Matrix(); fertig('SM_G_SRaeder',m)
m=M(); T1,T2=hx('7E8894'),hx('5E6A78') # Taube, 30 cm
m.ball((0,0,.13),.085,T1,(1.55,.95,1),3,rot=(0,-.25,0)); m.ball((.13,0,.23),.048,T2,sub=2); m.ball((.09,0,.18),.055,hx('4E7A72'),(1,.95,1.2),2); m.stab((.17,0,.23),(.205,0,.22),.010,GE,6); [m.ball((.15,s*.038,.24),.008,hx('E8602E'),sub=1) for s in(-1,1)]; [m.ball((-.02,s*.07,.145),.075,T2,(1.6,.3,.75),2) for s in(-1,1)]; m.box((-.17,0,.11),(.14,.07,.015),DUNKEL,.004,(0,-.2,0)); [m.stab((.01,s*.03,.07),(.02,s*.03,0),.007,RT,5) for s in(-1,1)]; fertig('SM_G_STaube',m)
q0=open('D:/BuildTheEiffel/Modelle/modelle.py',encoding='utf8').read(); i=q0.index('# ---------------------------------------------------------------- Ausgabe'); j=q0.index("print('FARBE'"); exec(q0[i:j]); print('GERAETE',{o.name:sum(len(p.vertices)-2 for p in o.data.polygons) for o in L})
k=q0.index('# Uebersicht'); e=q0.index("blatt('blatt_maschinen.png'"); exec(q0[k:e]); s.show_shadows=False; sc.view_settings.exposure=1; N={o.name:o for o in L}
q=open('D:/BuildTheEiffel/Modelle/vorort.py',encoding='utf8').read(); q=q[q.index('for o in sc.objects:\n'):]; q=q[:q.index("ansicht('blatt_ente.png'")]; exec(q)
A=[n[3:] for n in N]
for t in range(2):
    B=A[t*14:(t+1)*14]; ansicht(f'stadt_leben{t}.png',[(n,(-(k//5)*6,(k%5)*6,0)) for k,n in enumerate(B)],(1,-.3,.75))
print('FERTIG',len(A))
