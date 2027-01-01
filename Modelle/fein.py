# Fein gebaute Maschinen (ersetzen SM_W*, SM_V*, Schmiede, Werkbank und Bohrer der alten Skripte). Meter
q=open('D:/BuildTheEiffel/Modelle/modelle.py',encoding='utf8').read(); exec(q[:q.index('# ---------------------------------------------------------------- Block')])
random.seed(11); ZIEGEL,ZIEGEL2,GLUT,EISEN,EISEN2,ROST,MESS,KUPF,BETON,LACKG,LACKR,LACKT,LACKB,GUMMI,WARN,LICHT,GRN,TB,HOLZ2=[hx(x) for x in 'A8492F 8C3B27 FF8A2A 4A5059 6A727D 7A4A34 C79A3C B4693C A7A39A E0A021 B8402F 2C7F78 2F5F93 2A2C30 F2B92C FFE08A 66E07A 9A7657 8A5A34'.split()]
rnd=random.uniform
def schraube(m,c,r,ax='Z',col=EISEN2): m.zyl(c,r,r*.9,col,ax,seg=6,bev=0)
def reihe(m,a,b,n,r=.028,col=EISEN2): # Nietenreihe
    a,b=Vector(a),Vector(b)
    for i in range(n): m.ball(a.lerp(b,i/max(1,n-1)),r,col,sub=1)
def rohr(m,P,r,col,fl=True): # Rohr mit Boegen und Flanschen
    P=[Vector(p) for p in P]
    for a,b in zip(P,P[1:]):
        m.stab(a,b,r,col,12)
        if fl:
            d=(b-a).normalized()
            for t in(.0,1.): z=a.lerp(b,t)+d*(r*1.6 if t==0 else -r*1.6); m.stab(z-d*r*.28,z+d*r*.28,r*1.55,col,12)
    for p in P[1:-1]: m.ball(p,r*1.12,col,sub=2)
def uhr(m,c,r,ax='X',s=1): # Manometer
    d={'X':Vector((s,0,0)),'Y':Vector((0,s,0))}[ax]; c=Vector(c); m.zyl(c,r,r*.6,MESS,ax,seg=20,bev=.01); m.zyl(c+d*r*.32,r*.84,r*.1,WEISS,ax,seg=20,bev=0); o=Vector((0,.55,.35)) if ax=='X' else Vector((.55,0,.35)); m.stab(c+d*r*.42,c+d*r*.42+o*r,r*.07,LACKR,6)
def ventil(m,c,R,ax,col=LACKR):
    m.ring(c,R,R*.13,col,ax,seg=20); c=Vector(c); U,V={'X':((0,1,0),(0,0,1)),'Y':((1,0,0),(0,0,1)),'Z':((1,0,0),(0,1,0))}[ax]; U,V=Vector(U),Vector(V)
    for i in range(3): d=U*cos(i*pi/3)+V*sin(i*pi/3); m.stab(c-d*R,c+d*R,R*.08,col,6)
    m.ball(c,R*.2,MESS,sub=1)
def zahnrad(m,c,R,w,n,col,ax='Y',loch=True):
    m.ring(c,R*.86,R*.12,col,ax,seg=n*2,flach=w/(R*.24)); c=Vector(c); U,V={'X':((0,1,0),(0,0,1)),'Y':((1,0,0),(0,0,1))}[ax]; U,V=Vector(U),Vector(V); D=Vector((1,0,0)) if ax=='X' else Vector((0,1,0))
    for i in range(n):
        a=i*2*pi/n; o=c+(U*cos(a)+V*sin(a))*R*1.02; g=(R*.16,w,R*.13) if ax=='Y' else (w,R*.16,R*.13); m.box(o,g,col,.006,(0,-a,0) if ax=='Y' else (a,0,0))
    for i in range(5): a=i*2*pi/5; d=U*cos(a)+V*sin(a); m.stab(c,c+d*R*.8,R*.07,col,8)
    m.zyl(c,R*.2,w*1.5,col,ax,seg=14)
def leiter(m,a,h,b=.34,col=EISEN2,ax='Y'):
    d=Vector((0,b/2,0)) if ax=='Y' else Vector((b/2,0,0)); a=Vector(a)
    for s in(-1,1): m.stab(a+d*s,a+d*s+Vector((0,0,h)),.022,col,6)
    for i in range(int(h/.22)): z=Vector((0,0,.15+i*.22)); m.stab(a-d+z,a+d+z,.016,col,6)
def gelaender(m,P,z,h=.5,col=WARN):
    P=[Vector((*p,z)) for p in P]
    for a,b in zip(P,P[1:]):
        for t in(.5,1): m.stab(a+Vector((0,0,h*t)),b+Vector((0,0,h*t)),.02,col,6)
        n=max(1,int((b-a).length/.45))
        for i in range(n+1): p=a.lerp(b,i/n); m.stab(p,p+Vector((0,0,h)),.02,col,6)
def sockel(m,x,y,h=.26): # Betonsockel mit Kante, Ankern und Warnstreifen
    m.box((0,0,h/2),(x,y,h),BETON,.05); m.box((0,0,h+.012),(x-.24,y-.24,.03),hx('86837B'),.01)
    for a in(-1,1):
        for b in(-1,1): m.box((a*(x/2-.2),b*(y/2-.2),h+.03),(.2,.2,.03),EISEN,.006); schraube(m,(a*(x/2-.2),b*(y/2-.2),h+.07),.04)
        n=int(x/.24)
        for i in range(n): m.box((-x/2+.12+i*(x-.24)/(n-1),a*(y/2+.002),h*.72),(.1,.015,.09),WARN if i%2 else GUMMI,0,(0,.5,0))
def nagelbrett(m,c,g,col,r=.02): # Blechplatte mit Nieten am Rand
    m.box(c,g,col,.012); x,y,z=c; a=min(range(3),key=lambda i:g[i])
    for s in(-1,1):
        for t in(-.8,-.27,.27,.8):
            for vor in(-1,1):
                for quer in(0,1):
                    e=[i for i in range(3) if i!=a]; p=[x,y,z]; p[a]+=vor*g[a]/2; p[e[quer]]+=s*(g[e[quer]]/2-.04); p[e[1-quer]]+=t*g[e[1-quer]]/2; m.ball(p,r,EISEN2,sub=1)
def ibalken(m,l,b,h,c,o=(0,0,0),t=.18): m.box((o[0],o[1],o[2]+h/2*(1-t/2)),(l,b,h*t/2*1.2),c,.008); m.box((o[0],o[1],o[2]-h/2*(1-t/2)),(l,b,h*t/2*1.2),c,.008); m.box(o,(l,b*t,h),c,.004)
def fels(m,c,r,col,mat=0,sk=(1,1,1),sub=2,scharf=14,zack=.34,rot=None): # kantiger Bruchstein
    b=bmesh.new(); bmesh.ops.create_icosphere(b,subdivisions=sub,radius=1); s=random.random()*99
    for v in b.verts: v.co*=1+zack*noise.noise(v.co*1.5+Vector((s,s,s)))
    for i in range(7): # Bruchflaechen
        n=Vector((rnd(-1,1),rnd(-1,1),rnd(-1,1))).normalized(); d=rnd(.58,.86)
        for v in b.verts:
            k=v.co.dot(n)-d
            if k>0: v.co-=n*k
    m.add(b,col,mat,lage(c,rot or (rnd(0,3),rnd(0,3),rnd(0,3)))@Matrix.Diagonal((r*sk[0],r*sk[1],r*sk[2],1)),scharf)
# ---------------------------------------------------------------- Hochofen
def ziegelturm(m,prof,n0=22):
    z=prof[0][1]; k=0
    while z<prof[-1][1]-.02:
        for (r0,z0),(r1,z1) in zip(prof,prof[1:]):
            if z0<=z<=z1: r=r0+(r1-r0)*(z-z0)/max(1e-4,z1-z0); break
        n=max(12,int(n0*r)); 
        for i in range(n):
            a=(i+.5*(k%2))*2*pi/n; m.box((cos(a)*(r-.03),sin(a)*(r-.03),z+.055),(.10,2*pi*r/n*.93,.095),misch(ZIEGEL2,hx('C4623F'),random.random()),.012,(0,0,a))
        z+=.108; k+=1
m=M(); sockel(m,3.3,3.0); P=[(1.08,.3),(1.06,.95),(.98,1.5),(.80,2.3),(.64,2.95)]; m.dreh([(0,.28)]+[(r-.07,z) for r,z in P]+[(0,2.95)],hx('5A4A42'),28); ziegelturm(m,P)
for r,z in((1.10,.34),(1.085,.98),(.985,1.62),(.83,2.28),(.69,2.86)):
    m.ring((0,0,z),r,.045,EISEN,flach=1.7,seg=36)
    for i in range(18): a=i*2*pi/18; m.ball((cos(a)*(r+.045),sin(a)*(r+.045),z),.022,EISEN2,sub=1)
for i in range(8): a=i*pi/4+.39; m.stab((cos(a)*1.12,sin(a)*1.12,.34),(cos(a)*.72,sin(a)*.72,2.86),.032,EISEN,6)
m.dreh([(.70,2.9),(.86,3.02),(.88,3.1),(.62,3.12),(.58,3.45),(.50,3.52),(.50,3.40)],EISEN,28); m.zyl((0,0,3.36),.5,.05,hx('282421'),bev=0) # Gicht
gelaender(m,[(.92*cos(i*pi/6),.92*sin(i*pi/6)) for i in range(13)],3.08,.42); leiter(m,(.0,-1.13,.3),2.9,ax='X')
m.box((1.02,0,.66),(.30,.92,.86),EISEN,.05); m.box((1.16,0,.62),(.035,.52,.50),hx('201715'),.008); m.box((1.184,0,.405),(.018,.45,.045),hx('8D3118'),.006,mat=1); [m.box((1.19,s*.30,.66),(.1,.07,.62),EISEN2,.015) for s in(-1,1)]; m.box((1.19,0,.98),(.1,.68,.08),EISEN2,.015); reihe(m,(1.18,-.4,1.05),(1.18,.4,1.05),7) # Abstich
m.box((1.5,0,.34),(.75,.22,.06),hx('584033'),.02); m.box((1.5,0,.372),(.69,.155,.009),hx('BA4515'),.003,mat=1); [m.box((1.5,s*.16,.37),(.8,.07,.15),ZIEGEL2,.015) for s in(-1,1)]; [m.box((1.32,s*.62,.36),(.34,.34,.18),EISEN,.03) for s in(-1,1)]; [m.box((1.32,s*.62,.455),(.25,.25,.02),hx('713219'),.01,mat=1) for s in(-1,1)] # Rinne und Kokillen
m.ring((0,0,.80),1.30,.065,KUPF,seg=40) # Windring mit Duesen
for i in range(7): a=.75+i*(2*pi-1.5)/6; m.stab((cos(a)*1.3,sin(a)*1.3,.80),(cos(a)*1.0,sin(a)*1.0,.56),.04,KUPF,8); schraube(m,(cos(a)*1.3,sin(a)*1.3,.88),.045,col=MESS)
rohr(m,[(-1.28,-.35,.8),(-1.42,-.95,.8),(-1.42,-.95,1.25)],.07,KUPF)
m.zyl((-1.25,-.98,1.75),.27,2.9,EISEN,seg=20); [m.ring((-1.25,-.98,z),.275,.022,EISEN2,seg=20,flach=1.4) for z in(.5,1.1,1.7,2.3,2.9,3.15)]; m.dreh([(.27,0),(.12,.22),(.0,.24)],EISEN2,20,c=(-1.25,-.98,3.2)) # Winderhitzer
rohr(m,[(-1.25,-.98,3.38),(-1.25,-.98,3.55),(-.62,-.45,3.55),(-.48,-.35,3.3)],.075,EISEN2); uhr(m,(-.97,-.98,1.5),.12); uhr(m,(-.97,-.98,1.85),.09); ventil(m,(-1.25,-1.29,1.2),.14,'Y')
# Schraegaufzug mit Kuebel
A,B=Vector((-1.5,.75,.3)),Vector((-.5,.2,3.75)); s=Vector((.16,-.28,0)).normalized()*.19
for k in(-1,1): m.stab(A+s*k,B+s*k,.035,EISEN2,8)
for i in range(13): p=A.lerp(B,i/12); m.stab(p-s,p+s,.02,EISEN,6)
p=A.lerp(B,.55)+Vector((-.05,0,.14)); m.box(p,(.34,.34,.30),LACKG,.03,(0,-.25,-.5)); fels(m,p+Vector((0,0,.17)),.14,ROST); m.stab(p,B,.012,GUMMI,5); m.zyl(B,.1,.08,LACKR,'Y',seg=14); m.stab((-.98,.48,.3),A.lerp(B,.5),.04,EISEN)
for i in range(26): fels(m,(-1.25+rnd(-.28,.28),1.12+rnd(-.22,.22),.33+random.random()*.3),rnd(.08,.15),ROST if i%2 else GUMMI,sub=1)
m.box((-1.25,1.38,.45),(.95,.05,.36),HOLZ2,.01); m.stab((-.7,1.2,.3),(-.45,.9,1.25),.02,HOLZ); m.box((-.72,1.23,.33),(.2,.17,.03),EISEN2,.01) # Schaufel
m.zyl((1.2,-1.15,.62),.03,.72,EISEN); m.box((1.2,-1.15,1.05),(.14,.2,.24),LACKG,.02); m.ball((1.2,-1.15,1.22),.05,LICHT,mat=1,sub=1); fertig('SM_WF0',m)
# ---------------------------------------------------------------- Nietenpresse
m=M(); sockel(m,2.7,2.5); m.box((0,0,.52),(1.25,1.15,.52),LACKT,.05); reihe(m,(.635,-.5,.72),(.635,.5,.72),8); reihe(m,(.635,-.5,.33),(.635,.5,.33),8); m.box((0,0,.84),(1.45,1.3,.14),EISEN,.03); m.box((0,0,.97),(.72,.72,.16),EISEN2,.02) # Tisch
for a in(-1,1):
    for b in(-1,1): m.zyl((a*.24,b*.24,1.06),.055,.06,DUNKEL,seg=12,bev=.005); schraube(m,(a*.62,b*.56,.94),.045)
for k in(-1,1): # Saeulen
    m.zyl((0,k*.62,1.72),.10,1.75,EISEN2,seg=20); m.zyl((0,k*.62,1.0),.17,.22,EISEN,seg=20); m.zyl((0,k*.62,2.52),.17,.16,EISEN,seg=20); [schraube(m,(cos(a)*.13,k*.62+sin(a)*.13,1.12),.022) for a in(0,1.57,3.14,4.71)]
    for i in range(12): m.ring((0,k*.62,1.24+i*.028),.115,.014,STAHL,seg=16)
m.box((0,0,2.76),(.72,1.75,.36),LACKT,.07); reihe(m,(.365,-.75,2.88),(.365,.75,2.88),9); reihe(m,(.365,-.75,2.64),(.365,.75,2.64),9); m.box((.37,0,2.76),(.03,.55,.17),MESS,.01); m.zyl((0,0,3.12),.25,.42,EISEN,seg=22); [m.ring((0,0,z),.255,.02,EISEN2,seg=22) for z in(3.0,3.12,3.24)]; m.zyl((0,0,3.36),.29,.07,EISEN2,seg=22); [schraube(m,(cos(i*pi/4)*.24,sin(i*pi/4)*.24,3.42),.03) for i in range(8)] # Dampfzylinder
zahnrad(m,(-.52,-.15,2.55),.62,.11,26,MESS,'X'); zahnrad(m,(-.52,.72,2.2),.26,.12,12,EISEN2,'X'); m.stab((-.75,-.15,2.55),(-.2,-.15,2.55),.06,STAHL); m.stab((-.85,.72,2.2),(-.35,.72,2.2),.045,STAHL)
m.box((-.95,.72,.62),(.5,.62,.6),EISEN,.06); m.zyl((-.95,.72,1.02),.24,.62,LACKR,'Y',seg=20); [m.box((-.95+cos(a)*.24,.72,1.02+sin(a)*.24),(.02,.56,.05),hx('8E2F22'),0,(0,-a,0)) for a in[i*pi/6 for i in range(12)]]; m.zyl((-.80,.36,1.02),.13,.06,EISEN2,'Y',seg=16) # Motor mit Riemen
for s in(-.10,.10): m.stab((-.80,.36,1.02+s),(-.62,.60,2.2+s*2),.016,GUMMI,5)
rohr(m,[(0,.0,3.3),(.0,-.55,3.3),(-.35,-.98,3.0),(-.35,-.98,.4)],.05,KUPF); uhr(m,(.36,-.52,2.92),.12); uhr(m,(.36,-.52,2.63),.085); ventil(m,(-.35,-1.1,1.6),.13,'Y')
m.box((.98,.1,.60),(.62,1.0,.62),HOLZ,.02); [m.box((.98,.1,z),(.65,1.03,.05),EISEN,.008) for z in(.40,.80)]; [m.box((.98+a*.31,.1+b*.5,.62),(.07,.07,.68),EISEN2,.008) for a in(-1,1) for b in(-1,1)]
for i in range(48): x,y,z=.98+rnd(-.23,.23),.1+rnd(-.42,.42),.90+random.random()*.1; r=(rnd(0,3),rnd(0,3),0); m.zyl((x,y,z),.026,.13,EISEN2,seg=8,bev=0,rot=r); m.ball((x,y,z+.03),.045,STAHL,sub=1)
m.box((.55,.05,.99),(.55,.18,.03),STAHL,.008,(0,.28,0)); m.stab((.8,-.98,.26),(.8,-.98,1.2),.035,EISEN); m.box((.8,-.98,1.3),(.18,.28,.3),LACKG,.03); m.ball((.9,-.9,1.38),.035,GRN,mat=1,sub=1); m.ball((.9,-1.06,1.38),.035,hx('FF5A48'),mat=1,sub=1); m.stab((.87,-.98,1.25),(1.02,-.98,1.42),.018,STAHL); m.ball((1.03,-.98,1.43),.035,LACKR,sub=1); fertig('SM_WF1',m)
m=M(); m.zyl((0,0,.12),.13,1.0,STAHL,seg=20); m.box((0,0,-.40),(.62,1.42,.2),LACKG,.04); [m.zyl((0,k*.62,-.40),.17,.26,EISEN,seg=18) for k in(-1,1)]; reihe(m,(.315,-.45,-.40),(.315,.45,-.40),7); m.box((0,0,-.54),(.55,.6,.09),EISEN,.015); [m.zyl((a*.24,b*.24,-.61),.05,.1,DUNKEL,seg=12,bev=.01) for a in(-.7,.7) for b in(-.8,.8)]; [schraube(m,(a*.24,b*.5,-.28),.035) for a in(-1,1) for b in(-1,1)]; fertig('SM_VF1',m)
# ---------------------------------------------------------------- Walzwerk
m=M(); sockel(m,3.6,2.5)
for k in(-1,1):
    nagelbrett(m,(0,k*.80,.98),(.86,.2,1.42),LACKR); m.box((0,k*.80,.98),(.42,.26,1.2),EISEN,.03); m.box((0,k*.80,1.12),(.34,.3,.34),MESS,.03); m.box((0,k*.80,.62),(.34,.3,.3),MESS,.03); m.box((0,k*.80,1.78),(1.0,.36,.2),LACKG,.04); m.zyl((0,k*.80,2.02),.075,.42,STAHL,seg=14); [m.ring((0,k*.80,1.92+i*.045),.078,.012,EISEN2,seg=14) for i in range(7)]; ventil(m,(0,k*.80,2.26),.26,'Z'); [schraube(m,(a*.42,k*.80,1.90),.04) for a in(-1,1)]
    m.box((0,k*.62,.56),(3.3,.08,.18),EISEN,.015); reihe(m,(-1.6,k*.665,.56),(1.6,k*.665,.56),18,.02); [m.box((x,k*.62,.38),(.1,.12,.26),EISEN,.01) for x in(-1.5,-.85,.85,1.5)]
m.stab((0,-.8,1.86),(0,.8,1.86),.05,EISEN)
for i in range(8):
    x=-1.52+i*.2 if i<5 else .72+(i-5)*.38
    m.zyl((x,0,.60),.07,1.18,STAHL,'Y',seg=14); [m.zyl((x,k*.67,.60),.05,.05,MESS,'Y',seg=10,bev=0) for k in(-1,1)]
for x in(1.0,1.42): m.zyl((x,0,.60),.07,1.18,STAHL,'Y',seg=14)
m.zyl((0,0,.60),.23,1.35,STAHL,'Y',seg=26); m.box((-.92,0,.78),(1.45,.86,.12),GLUT,.03,mat=1); m.box((.92,0,.73),(1.5,.9,.045),hx('C9603A'),.01) # glueht noch
m.box((.95,1.02,.62),(.85,.55,.68),LACKB,.06); m.zyl((.95,1.02,1.12),.27,.78,LACKB,'X',seg=22); [m.ring((.95+x,1.02,1.12),.275,.018,hx('224A75'),'X',seg=22) for x in(-.3,-.18,-.06,.06,.18,.3)]; m.zyl((.45,1.02,1.12),.05,.3,STAHL,'X'); zahnrad(m,(.0,1.08,1.12),.30,.12,16,EISEN2,'Y'); zahnrad(m,(.0,1.08,.58),.24,.12,13,MESS,'Y'); m.box((.35,1.05,.95),(.2,.2,.5),EISEN,.03)
gelaender(m,[(-1.7,-1.12),(1.7,-1.12)],.26,.5); [m.box((-.95+rnd(-.03,.03),.98+rnd(-.02,.02),.30+i*.05),(1.0,.48,.04),misch(EISEN,STAHL,random.random()),.006,(0,0,rnd(-.05,.05))) for i in range(9)]; [m.box((-.95+x,.98,.76),(.05,.52,.02),WARN,0) for x in(-.3,.3)]
uhr(m,(.505,-.8,1.35),.1); rohr(m,[(-.55,-.8,1.7),(-.8,-.8,1.7),(-.8,-.98,1.4),(-.8,-.98,.3)],.035,KUPF); [m.zyl((-.55+i*.15,0,1.52),.02,.12,KUPF,r2=.035,seg=8,bev=0) for i in range(0)]; m.stab((1.62,-.92,.26),(1.62,-.92,1.5),.03,EISEN); m.ball((1.62,-.92,1.56),.07,LICHT,mat=1,sub=2); fertig('SM_WF2',m)
m=M(); m.zyl((0,0,0),.265,1.32,STAHL,'Y',seg=30); [m.ring((0,y,0),.268,.012,EISEN2,'Y',seg=30) for y in(-.6,-.3,0,.3,.6)]; [m.zyl((0,k*.70,0),.13,.12,EISEN2,'Y',seg=18) for k in(-1,1)]; [m.box((.255*cos(a*pi/5),0,.255*sin(a*pi/5)),(.03,1.28,.035),EISEN,.004,(0,-a*pi/5,0)) for a in range(10)]; fertig('SM_VF2',m)
# ---------------------------------------------------------------- Traegerwerkstatt
m=M(); sockel(m,3.6,2.8)
for x in(-1.1,0,1.1): # Boecke mit Rollen
    for k in(-1,1): m.stab((x,k*.46,.28),(x,k*.20,.80),.05,HOLZ); m.stab((x-.16,k*.33,.5),(x+.16,k*.33,.5),.03,HOLZ2)
    m.box((x,0,.84),(.2,1.05,.12),HOLZ,.02); m.zyl((x,0,.925),.045,.6,STAHL,'Y',seg=12); [m.box((x,k*.36,.95),(.09,.05,.14),EISEN,.01) for k in(-1,1)]
ibalken(m,2.75,.34,.36,TB,(0,0,1.15)); [m.ball((-1.28+i*.16,k*.12,1.345),.026,hx('6E5440'),sub=1) for i in range(17) for k in(-1,1)]; [m.box((x,k*.105,1.15),(.05,.12,.29),TB,.006) for x in(-1.2,-.6,0,.6,1.2) for k in(-1,1)]; m.box((.15,.0,1.352),(.4,.3,.03),hx('B08A63'),.006)
for k in(-1,1): # Portalkran
    nagelbrett(m,(k*1.48,0,1.45),(.14,.34,2.36),LACKB); [m.stab((k*1.48,s*.75,.28),(k*1.48,s*.12,1.5),.04,LACKB) for s in(-1,1)]; m.box((k*1.48,0,.33),(.3,1.7,.1),EISEN,.02); [m.zyl((k*1.48,s*.7,.36),.08,.12,STAHL,'X',seg=14) for s in(-1,1)]; m.stab((k*1.42,0,2.2),(k*1.0,0,2.56),.04,LACKB)
m.box((0,0,2.60),(3.15,.10,.26),LACKB,.02); [m.box((0,0,z),(3.15,.30,.05),LACKB,.01) for z in(2.48,2.73)]; reihe(m,(-1.4,-.055,2.60),(1.4,-.055,2.60),20,.02); m.box((0,-.17,2.6),(.62,.03,.17),WARN,.01)
for i in range(7): ibalken(m,2.5,.2,.2,misch(TB,ROST,random.random()*.5),(rnd(-.04,.04),-1.02+(i%3)*.23+.1*(i//3%2),.40+(i//3)*.21)) # Lager
[m.stab((x,-1.25,.27),(x,-1.25,1.0),.03,EISEN) for x in(-1,1)]; [m.stab((x,-.48,.27),(x,-.48,.9),.03,EISEN) for x in(-1,1)]
m.zyl((1.35,.98,.72),.13,.85,LACKR,seg=18); m.dreh([(.13,0),(.05,.12),(.05,.17),(0,.17)],LACKR,18,c=(1.35,.98,1.14)); m.zyl((1.08,1.02,.68),.13,.78,LACKB,seg=18); m.dreh([(.13,0),(.05,.12),(.05,.17),(0,.17)],LACKB,18,c=(1.08,1.02,1.07)); uhr(m,(1.35,.92,1.38),.06,'Y',-1); uhr(m,(1.08,.96,1.30),.06,'Y',-1); m.stab((1.0,.85,.95),(1.46,.85,.95),.015,GUMMI,5); [m.stab((1.2-.18*i,1.0-.12*i*i*.3,1.3-.12*i),(1.02-.18*i,1.0-.12*(i+1)**2*.3,1.18-.12*i),.016,LACKR,5) for i in range(4)] # Gasflaschen
m.box((-.95,1.0,.60),(1.1,.5,.08),HOLZ,.015); [m.box((-.95+a*.48,1.0+b*.18,.42),(.08,.08,.32),HOLZ2,.01) for a in(-1,1) for b in(-1,1)]; m.box((-1.2,1.0,.70),(.2,.18,.14),LACKT,.02); m.box((-1.2,1.0,.80),(.26,.1,.08),EISEN2,.015); m.stab((-.85,.9,.66),(-.45,1.05,.66),.02,HOLZ); m.box((-.45,1.05,.68),(.08,.18,.08),EISEN2,.015); [m.box((-.7+i*.09,1.12,.655),(.05,.16,.02),STAHL,.004) for i in range(3)]; fertig('SM_WF3',m)
m=M(); m.box((0,0,.06),(.46,.44,.22),LACKG,.04); [m.zyl((a*.15,b*.17,.27),.07,.05,STAHL,'Y',seg=14) for a in(-1,1) for b in(-1,1)]; m.zyl((0,.27,.05),.13,.14,LACKR,'Y',seg=18); m.zyl((0,0,-.22),.075,.44,STAHL,seg=16); [m.ring((0,0,-.08-i*.05),.078,.01,EISEN2,seg=14) for i in range(6)]; m.box((0,0,-.52),(.28,.24,.24),EISEN,.03); reihe(m,(.145,-.08,-.52),(.145,.08,-.52),3,.02); m.zyl((0,0,-.70),.06,.14,EISEN2,r2=.09,seg=14); m.ball((0,0,-.80),.06,GLUT,sub=2,mat=1); [m.stab((s*.06,-.12,-.45),(s*.16,-.2,.0),.014,GUMMI,5) for s in(-1,1)]; fertig('SM_VF3',m)
# ---------------------------------------------------------------- Feldschmiede, vorn = -Y, 2,7 x 2,1 m
m=M(); m.box((0,0,.06),(2.75,2.15,.12),BETON,.03); m.box((0,0,.46),(2.42,1.8,.72),hx('5E4A40'),.02)
for j in range(6):
    z=.18+j*.125
    for s,l,n in(('x',2.48,9),('y',1.86,7)):
        for k in(-1,1):
            for i in range(n):
                p=-l/2+(i+.5*(1+j%2*.6))*l/(n+.3); g=l/(n+.3)*.93; c=misch(ZIEGEL2,hx('C4623F'),random.random())
                if s=='x' and k<0 and abs(p)<.34 and j<4: continue
                m.box((p,k*.92,z) if s=='x' else (k*1.22,p,z),(g,.08,.112) if s=='x' else (.08,g,.112),c,.01)
m.box((0,-.90,.42),(.62,.06,.44),GUMMI,.01); m.box((0,-.933,.30),(.48,.012,.026),hx('8D3118'),.005,mat=1); m.box((0,-.95,.68),(.76,.1,.1),EISEN,.015) # Aschetuer
m.box((0,0,.93),(2.62,2.0,.09),hx('8B867C'),.02); m.ring((.1,-.05,.98),.62,.07,ZIEGEL2,seg=26,flach=1.1)
for i in range(60):
    a,d=rnd(0,6.3),rnd(0,.52); h=(d<.4 and i%4==0); fels(m,(.1+cos(a)*d,-.05+sin(a)*d,1.0+(.5-d)*.18),rnd(.05,.10),hx('632718' if i%2 else '8D341A') if h else hx('2A2320'),1 if h else 0,sub=2)
m.dreh([(0,0),(.12,0),(.19,.22),(.17,.22),(.11,.05),(0,.05)],EISEN,18,c=(.05,.05,1.12)); m.zyl((.05,.05,1.30),.145,.015,hx('A53D1C'),seg=24,bev=.004,mat=1) # Tiegel
for x in(-1.1,1.1):
    for y in(-.8,.8): m.stab((x,y,.95),(x*.92,y*.92,2.15),.04,EISEN); m.box((x,y,.99),(.16,.16,.04),EISEN2,.008)
# Hollow, closed sheet-metal chimney hood. A genuine inner skin, not two-sided material or a blocked exhaust.
b=bmesh.new()
rings=[[b.verts.new((r*cos(pi/4+i*pi/2),r*sin(pi/4+i*pi/2),z)) for i in range(4)] for r,z in ((1.58,2.125),(.34,3.075),(.275,3.075),(1.515,2.125))]
for j in range(4):
    a,c=rings[j],rings[(j+1)%4]
    for i in range(4): k=(i+1)%4; b.faces.new((a[i],a[k],c[k],c[i]))
bmesh.ops.recalc_face_normals(b,faces=b.faces[:]); b.normal_update()
assert all(e.is_manifold for e in b.edges) and b.calc_volume(signed=True)>0,'forge hood must have outward oriented watertight thickness'
from mathutils.bvhtree import BVHTree
hood_bvh=BVHTree.FromBMesh(b)
for x,y in ((.6,0),(-.6,0),(0,.6),(0,-.6)):
    hit,normal,_,_=hood_bvh.ray_cast(Vector((x,y,1.3)),Vector((0,0,1)),2.0)
    assert hit is not None and normal.z<-.1,('missing downward-facing inner hood',x,y,normal)
assert hood_bvh.ray_cast(Vector((0,0,1.3)),Vector((0,0,1)),2)[0] is None,'keep chimney throat open'
print('KZ_FORGE_HOOD_MANIFOLD',(len(b.verts),len(b.edges),len(b.faces)),b.calc_volume(signed=True),flush=True)
m.add(b,EISEN)
for s in(-1,1): m.box((0,s*1.1,2.13),(2.28,.06,.12),EISEN2,.012); m.box((s*1.1,0,2.13),(.06,2.28,.12),EISEN2,.012); reihe(m,(-1.05,s*1.135,2.13),(1.05,s*1.135,2.13),12,.02); reihe(m,(s*1.05,-1.05,2.18),(s*.27,-.27,3.02),9,.02); reihe(m,(s*1.05,1.05,2.18),(s*.27,.27,3.02),9,.02)
m.zyl((0,0,3.55),.23,1.1,EISEN,seg=18); [m.ring((0,0,z),.235,.02,EISEN2,seg=18) for z in(3.1,3.45,3.8,4.05)]; m.dreh([(.4,4.22),(.05,4.42),(0,4.42)],EISEN2,18); [m.stab((cos(a)*.2,sin(a)*.2,4.08),(cos(a)*.3,sin(a)*.3,4.26),.015,EISEN2,5) for a in(0,2.1,4.2)]
# Blasebalg links
for k in(-1,1): m.box((-1.78,0,.62+k*.17),(.95,.62,.05),HOLZ,.02,(0,k*.16,0))
for i in range(5): m.box((-1.80-.02*i%.03,0,.50+i*.06),(.84-.05*abs(i-2),.56+.04*(i%2),.045),hx('6B4128'),.02)
m.stab((-1.35,0,.62),(-1.2,0,.70),.06,EISEN); m.stab((-2.15,0,.8),(-1.75,0,1.45),.025,HOLZ); m.stab((-1.75,0,1.45),(-1.05,0,1.5),.025,HOLZ); [m.box((-1.8,s*.38,.36),(.09,.07,.62),HOLZ2,.01) for s in(-1,1)]
for i,x in enumerate((.35,.62,.89)): m.stab((x,-1.02,1.35),(x,-1.0,.55),.018,EISEN2,6); m.box((x,-1.01,.53),(.09,.03,.1),EISEN2,.01)
m.stab((.2,-1.03,1.33),(1.08,-1.03,1.33),.02,EISEN); m.stab((1.08,-1.03,1.33),(1.08,-.9,1.0),.02,EISEN); m.stab((.2,-1.03,1.33),(.2,-.9,1.0),.02,EISEN)
m.dreh([(0,.0),(.26,0),(.29,.45),(.26,.47),(.23,.4),(0,.4)],HOLZ2,18,c=(1.62,-.55,0)); m.zyl((1.62,-.55,.41),.23,.02,hx('5C8FA3'),seg=18,bev=0); [m.ring((1.62,-.55,z),.283,.012,EISEN,seg=18) for z in(.12,.34)]
m.box((1.62,.45,.2),(.62,.85,.36),HOLZ,.02); [fels(m,(1.62+rnd(-.2,.2),.45+rnd(-.3,.3),.42+rnd(0,.08)),rnd(.08,.13),GUMMI if i%2 else ROST,sub=1) for i in range(14)]; fertig('SM_G_Esse',m)
# ---------------------------------------------------------------- Werkbank, vorn = -Y
m=M(); [m.box((0,-.52+i*.21,.90),(2.8,.195,.09),misch(HOLZ,HOLZ2,random.random()),.012) for i in range(6)]; m.box((0,-.60,.80),(2.8,.05,.14),HOLZ2,.01)
for x in(-1.25,1.25):
    for y in(-.48,.48): m.box((x,y,.43),(.14,.14,.86),HOLZ2,.015); m.box((x,y,.05),(.17,.17,.1),EISEN,.01)
    m.box((x,0,.24),(.09,.85,.09),HOLZ2,.01)
m.box((0,0,.25),(2.5,.8,.05),HOLZ,.01); m.box((.85,-.42,.66),(.8,.4,.2),HOLZ,.015); m.box((.85,-.63,.66),(.7,.02,.15),HOLZ2,.01); m.ball((.85,-.66,.66),.035,MESS,sub=2) # Schublade
m.dreh([(.0,.90),(.21,.90),(.19,.96),(.0,.96)],HOLZ2,16,c=(-.8,-.08,0)); m.box((-.8,-.08,1.0),(.42,.26,.07),EISEN,.02); m.box((-.8,-.08,1.07),(.24,.17,.12),EISEN,.03); m.box((-.8,-.08,1.18),(.55,.24,.13),STAHL,.02); m.zyl((-.40,-.08,1.19),.10,.34,STAHL,'X',r2=.015,seg=16,bev=0); m.box((-1.12,-.08,1.20),(.14,.2,.09),STAHL,.015); m.box((-.86,-.08,1.262),(.22,.09,.035),GLUT,.008,mat=1) # Amboss
m.box((.95,-.42,1.02),(.26,.30,.13),LACKT,.02); m.box((.95,-.57,1.13),(.30,.07,.14),LACKT,.012); m.box((.95,-.45,1.13),(.30,.07,.14),LACKT,.012); [m.box((.95,y,1.17),(.28,.015,.07),STAHL,.003) for y in(-.53,-.49)]; m.zyl((.95,-.70,1.08),.022,.24,STAHL,'Y',seg=10); m.stab((.82,-.80,1.08),(1.08,-.80,1.08),.012,STAHL,6) # Schraubstock
m.stab((-.42,-.38,.975),(.02,-.30,.975),.022,HOLZ); m.box((.05,-.295,.985),(.10,.20,.085),EISEN2,.015); [m.box((.25+.02*i,.12+.01*i,.955+i*.018),(.55,.34,.014),misch(EISEN2,STAHL,random.random()),.003,(0,0,rnd(-.08,.08))) for i in range(5)]
m.box((.62,-.18,.99),(.05,.05,.1),TB,0); ibalken(m,.75,.09,.10,TB,(.28,-.12,1.0)); m.box((1.15,.15,1.02),(.36,.42,.15),HOLZ2,.01); [(m.zyl((1.15+rnd(-.12,.12),.15+rnd(-.15,.15),1.10),.018,.09,STAHL,seg=7,bev=0,rot=(rnd(0,3),rnd(0,3),0)),m.ball((1.15+rnd(-.12,.12),.15+rnd(-.15,.15),1.12),.032,EISEN2,sub=1)) for i in range(26)]
[m.box((0,.62,1.13+i*.21),(2.8,.05,.20),misch(HOLZ,HOLZ2,.2+random.random()*.6),.01) for i in range(6)]; [m.box((x,.66,1.3),(.1,.07,1.7),HOLZ2,.01) for x in(-1.25,1.25)] # Werkzeugwand
for i in range(4): x=-1.1+i*.27; m.stab((x,.56,1.45),(x,.56,1.98),.02,HOLZ,8); m.box((x,.56,2.0),(.07+.03*i,.07,.09+.012*i),EISEN2,.012); m.box((x,.585,1.87),(.10,.05,.03),EISEN,.004)
for i in range(4): x=.05+i*.16; h=.42-.05*i; m.box((x,.575,1.78),(.035,.02,h),STAHL,.005); [m.ring((x,.575,1.78+s*h/2),.032,.012,STAHL,'Y',seg=12) for s in(-1,1)]
m.stab((.80,.57,1.95),(.80,.57,1.62),.016,LACKR); m.stab((.86,.57,1.95),(.86,.57,1.62),.016,LACKR); m.box((.83,.57,2.0),(.09,.03,.12),EISEN2,.01); m.box((1.13,.575,1.85),(.42,.012,.13),STAHL,.002,(0,.1,0)); m.box((.92,.575,1.85),(.13,.03,.15),HOLZ,.02)
m.box((-.1,.50,2.33),(1.3,.26,.035),HOLZ2,.008); [m.zyl((-.6+i*.2,.50,2.42),.06,.14,(LACKG,LACKR,LACKB,MESS,LACKT,EISEN2)[i],seg=14) for i in range(6)]; m.stab((.9,.62,2.3),(.9,.05,2.42),.015,EISEN); m.dreh([(.0,.12),(.05,.11),(.14,0),(.12,0),(.0,.08)],LACKG,18,c=(.9,.05,2.28)); m.ball((.9,.05,2.30),.05,LICHT,mat=1,sub=2)
m.dreh([(0,0),(.16,0),(.2,.3),(.17,.3),(.13,.03),(0,.03)],EISEN2,16,c=(-.35,.1,.28)); m.box((.35,.0,.40),(.5,.4,.24),LACKR,.03); m.stab((.18,0,.56),(.52,0,.56),.018,EISEN); fertig('SM_G_Bank',m)
# ---------------------------------------------------------------- Lieferung: Rampe leer, Bunker fuer Erz und Kohle, Schaufelrad
m=M(); m.box((0,0,.05),(5.6,5.6,.1),BETON,.03); [m.box((s*2.72,0,.13),(.12,5.5,.08),WARN,.01) for s in(-1,1)]; [m.box((x,0,.105),(.08,5,.012),hx('86837B'),0) for x in(-1.8,-.9,0,.9,1.8)]
for y in(-2.3,2.3): m.stab((-2.4,y,.1),(-2.4,y,1.3),.05,EISEN); m.box((-2.4,y,1.36),(.13,.13,.13),WARN,.02)
m.stab((-2.4,-2.3,1.05),(-2.4,2.3,1.05),.018,EISEN2); m.box((-2.42,0,1.05),(.05,1.5,.62),HOLZ,.02); fertig('SM_G_Rampe',m)
def bunker(n,fl,a,b):
    m=M(); 
    for x in(-1.55,1.55):
        for y in(-1.55,1.55): m.box((x,y,1.85),(.2,.2,3.5),EISEN,.015); m.box((x,y,.14),(.46,.46,.1),EISEN2,.015); [schraube(m,(x+c*.16,y+d*.16,.2),.035) for c in(-1,1) for d in(-1,1)]
    for z0,z1 in((.3,2.6),(2.6,.3)): [m.stab((-1.5,s*1.55,z0),(1.5,s*1.55,z1),.035,EISEN2) for s in(1,)]
    bm=bmesh.new(); bmesh.ops.create_cone(bm,cap_ends=False,segments=4,radius1=.55,radius2=2.45,depth=1.5); m.add(bm,fl,0,Matrix.Translation((0,0,2.75))@Matrix.Rotation(pi/4,4,'Z')) # Trichter
    for s in(-1,1): nagelbrett(m,(0,s*1.75,3.85),(3.6,.08,.85),fl); nagelbrett(m,(s*1.75,0,3.85),(.08,3.6,.85),fl); [m.box((x,s*1.82,3.85),(.1,.08,.95),EISEN,.01) for x in(-1.2,-.4,.4,1.2)]; m.box((0,s*1.78,4.3),(3.75,.14,.1),EISEN,.015); m.box((s*1.78,0,4.3),(.14,3.75,.1),EISEN,.015)
    m.box((0,0,4.0),(3.4,3.4,.3),b,.05); [fels(m,(rnd(-1.4,1.4),rnd(-1.4,1.4),4.12+rnd(0,.12)),rnd(.2,.42),a if i%3 else b,sub=1) for i in range(60)]; [fels(m,(rnd(-.6,.6),rnd(-.6,.6),4.45+rnd(0,.22)),rnd(.25,.4),a if i%2 else b,sub=1) for i in range(14)]
    m.box((0,0,1.55),(.95,.95,1.0),EISEN,.04); reihe(m,(.48,-.4,1.98),(.48,.4,1.98),6); m.box((0,0,.72),(1.1,.95,.10),GUMMI,.02); [m.zyl((x,0,.62),.07,.95,STAHL,'Y',seg=12) for x in(-.5,0,.5)]; [fels(m,(rnd(-.45,.45),rnd(-.3,.3),.82),rnd(.09,.16),a if i%2 else b,sub=1) for i in range(12)]
    leiter(m,(-1.9,.6,.1),4.2); gelaender(m,[(-1.95,1.0),(-1.95,-1.7)],3.4,.6) ; m.box((-1.98,-.3,3.38),(.42,2.8,.05),EISEN2,.01); m.box((1.1,-1.15,.75),(.7,.6,.7),LACKB,.05); m.zyl((1.1,-1.15,1.2),.24,.62,LACKB,'X',seg=20); [m.ring((1.1+x,-1.15,1.2),.245,.016,EISEN2,'X',seg=18) for x in(-.2,-.1,0,.1,.2)]; rohr(m,[(1.1,-1.15,1.42),(1.1,-1.15,1.75),(.4,-.5,1.75)],.045,KUPF); uhr(m,(1.46,-1.15,.85),.12)
    m.stab((1.75,1.75,4.3),(1.75,1.75,4.95),.03,EISEN); m.ball((1.75,1.75,5.0),.09,LICHT,mat=1,sub=2); fertig(n,m)
bunker('SM_G_BunkerErz',LACKG,hx('9C4128'),hx('70301F')); bunker('SM_G_BunkerKohle',LACKB,hx('2A2C33'),hx('17181C'))
m=M(); m.zyl((0,0,0),.10,1.0,STAHL,'Y',seg=16); [m.ring((0,s*.42,0),.42,.035,WARN,'Y',seg=28) for s in(-1,1)]
for i in range(8): a=i*pi/4; m.box((cos(a)*.30,0,sin(a)*.30),(.32,.84,.03),EISEN2,.008,(0,-a,0)); m.box((cos(a)*.45,0,sin(a)*.45),(.05,.84,.13),EISEN,.01,(0,-a-.4,0))
fertig('SM_G_Schaufelrad',m)
# ---------------------------------------------------------------- Kranpult: Bedienstand am Boden, vorn = +X
m=M(); m.box((0,0,.06),(2.2,2.0,.12),BETON,.03); m.box((-.75,0,.62),(.55,1.5,1.0),LACKG,.05); reihe(m,(-.47,-.68,1.05),(-.47,.68,1.05),9); m.box((-.68,0,1.2),(.62,1.55,.09),EISEN,.02,(0,.28,0))
for s in(-1,1): m.zyl((-.62,s*.48,1.25),.07,.06,GUMMI,seg=14); m.stab((-.62,s*.48,1.25),(-.56,s*.48,1.52),.02,STAHL); m.ball((-.555,s*.48,1.55),.055,LACKR if s>0 else GUMMI,sub=2)
uhr(m,(-.80,-.12,1.38),.11); uhr(m,(-.80,.14,1.38),.11); [m.ball((-.52,-.2+i*.13,1.20),.028,(GRN,LICHT,hx('FF5A48'),LICHT)[i],mat=1,sub=1) for i in range(4)]
m.stab((.35,0,.12),(.35,0,.52),.06,EISEN); m.box((.35,0,.58),(.48,.48,.1),hx('7A3B24'),.04); m.box((.57,0,.86),(.09,.46,.5),hx('7A3B24'),.04)
for x in(-1.0,1.0):
    for y in(-.92,.92): m.stab((x,y,.1),(x,y,2.35),.035,EISEN)
for i in range(6): m.box((-1.0+i*.42,0,2.42+.02*(i%2)),(.44,2.2,.03),LACKG if i%2 else WEISS,.008)
m.box((-1.0,0,1.62),(.02,1.8,1.2),hx('9FC4CF'),0) if False else None; m.stab((1.0,-.92,2.4),(1.0,-.92,2.75),.03,EISEN); m.ball((1.0,-.92,2.8),.08,hx('FF9A3A'),mat=1,sub=2); fertig('SM_G_Pult',m)
# ---------------------------------------------------------------- Knollen in der Mine (Radius 1) und Handstuecke, Schaufel und Spitzhacke
def knolle(n,g1,g2,erz):
    m=M(); fels(m,(0,0,0),.80,g1,sk=(1.05,.95,.85),sub=3,scharf=10)
    for i in range(15): d=Vector((rnd(-1,1),rnd(-1,1),rnd(-.7,1))).normalized(); fels(m,d*rnd(.45,.66),rnd(.24,.42),g1 if i%2 else g2,sub=2,scharf=12)
    for i in range(46 if erz else 30):
        d=Vector((rnd(-1,1),rnd(-1,1),rnd(-.6,1))).normalized(); p=d*rnd(.70,.84)
        if erz: fels(m,p,rnd(.07,.15),hx('D8743A') if i%3 else hx('E9A45C'),sk=(1,.7,.7),sub=1,scharf=5)
        else: m.box(p,(rnd(.12,.3),rnd(.1,.24),rnd(.03,.07)),hx('50555F') if i%3 else hx('0F1013'),.004,(rnd(-.5,.5),rnd(-.5,.5),rnd(0,3)))
    fertig(n,m)
knolle('SM_G_KnolleErz',hx('7C4433'),hx('9A4B30'),True); knolle('SM_G_KnolleKohle',hx('25272D'),hx('191A1E'),False)
def stiel(m,l,c=HOLZ): m.stab((0,0,-.12),(0,0,l),.022,c,10); m.ball((0,0,-.12),.028,c,sub=1)
m=M(); stiel(m,.62); m.box((0,0,-.15),(.03,.17,.04),HOLZ2,.012); m.zyl((0,0,.62),.03,.12,EISEN,seg=12); b=bmesh.new(); bmesh.ops.create_grid(b,x_segments=6,y_segments=8,size=.5)
for v in b.verts: y,z=v.co.x,v.co.y+.5; w=.26*(1 if z<.55 else (1-((z-.55)/.45)**2*.85)); v.co=Vector((.05*(1-4*y*y)*-1+.05+.04*z,y*w,z*.32))
r=bmesh.ops.solidify(b,geom=b.faces[:],thickness=.012); m.add(b,STAHL,0,Matrix.Translation((0,0,.64))@Matrix.Rotation(pi,4,'Z')); fertig('SM_Z_S',m) # Schaufelblatt zur Schaufelseite drehen, Stiel bleibt gleich
m=M(); stiel(m,.66); m.box((0,0,.66),(.08,.06,.11),EISEN,.012)
for s in(-1,1):
    P=[Vector((s*x,0,.67+.05-.05*(x/.34)**2*2.4)) for x in(.03,.12,.21,.29,.36)]
    for i,(a,c) in enumerate(zip(P,P[1:])): m.stab(a,c,.030-.006*i,EISEN2 if i<3 else STAHL,8)
fertig('SM_Z_P',m)
i=q.index('# ---------------------------------------------------------------- Ausgabe'); j=q.index("print('FARBE'"); exec(q[i:j]); print('GERAETE',{o.name:sum(len(p.vertices)-2 for p in o.data.polygons) for o in L})
k=q.index('# Uebersicht'); e=q.index("blatt('blatt_maschinen.png'"); exec(q[k:e]); s.show_shadows=False; sc.view_settings.exposure=1; N={o.name:o for o in L}
blatt('blatt_fein.png',[N['SM_'+x] for x in('WF0','WF1','WF2','WF3','G_Esse','G_Bank','G_BunkerErz','G_Pult','G_KnolleErz','G_KnolleKohle','VF1','VF3')],4,6)
sc.render.film_transparent=True; sc.render.resolution_x=sc.render.resolution_y=160; sc.view_settings.view_transform='Standard'
for o in sc.objects:
    if o.type=='MESH': o.hide_render=True; o.location=(0,0,0); o.rotation_euler=(0,0,0)
def cp(n,p,r=(0,0,0),f=1): o=bpy.data.objects.new('k',N['SM_'+n].data); sc.collection.objects.link(o); o.location=p; o.rotation_euler=r; o.scale=(f,f,f); return o
Bi={'B_W0':[('WF0',(0,0,0))],'B_W1':[('WF1',(0,0,0)),('VF1',(0,0,2.0))],'B_W2':[('WF2',(0,0,0)),('VF2',(0,0,1.12))],'B_W3':[('WF3',(0,0,0)),('VF3',(.3,0,2.4))],'B_B0':[('G_BunkerErz',(0,0,0))],'B_B1':[('G_BunkerKohle',(0,0,0))],'B_I4':[('G_KnolleErz',(0,0,0))],'B_I5':[('G_KnolleKohle',(0,0,0))]}
for n,T in Bi.items():
    K=[cp(*t) for t in T]; bpy.context.view_layer.update(); P=[o.matrix_world@Vector(c) for o in K for c in o.bound_box]; mi=(Vector([min(p[i] for p in P) for i in range(3)])+Vector([max(p[i] for p in P) for i in range(3)]))/2; g=.92*max((a-mi).length for a in P)*2
    d=Vector((.8,-1,.55)).normalized(); cam.location=mi+d*60; cam.data.clip_end=300; cam.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler(); cam.data.ortho_scale=g; sc.render.filepath='D:/BuildTheEiffel/Modelle/bilder/'+n+'.png'; bpy.ops.render.render(write_still=True)
    for o in K: bpy.data.objects.remove(o)
print('FERTIG')
