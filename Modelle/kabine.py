# Krankabine mit Pult, Glasboden, Galerie und Reling, dazu Monitor und Hebel. Meter, Nullpunkt = Drehkranz, Boden bei -2
f_=open('D:/BuildTheEiffel/Modelle/fein.py',encoding='utf8').read(); exec(f_[:f_.index('# ---',f_.index('def ibalken')) if '# ---' in f_[f_.index('def ibalken'):] else f_.index('def fels')])
MS.append(bpy.data.materials.new('Glas')); GL=hx('BFE6EA'); LEDER=hx('4B2F22'); INNEN=hx('D9CDB4'); Z0=-2
def scheibe(m,c,g): m.box(c,g,GL,0,mat=2)
# ---- Galerie: steht fest am Mast, Ausschnitt fuer Mast und Aufzug
m=M(); n=38
for i in range(n):
    y=-3.75+(i+.5)*7.5/n; x=(3.8**2-y*y)**.5; S=[(-x,x)]
    def ab(S,a,b): return [q for s,e in S for q in((s,min(e,a)),(max(s,b),e)) if q[1]-q[0]>.04]
    if abs(y)<1.08: S=ab(S,-1.08,1.08)
    if abs(y)<.92: S=ab(S,1.0,3.04)
    for a,b in S: m.box(((a+b)/2,y,Z0-.03),(b-a,.165,.05),EISEN2 if i%2 else EISEN,0)
m.ring((0,0,Z0-.05),3.8,.06,LACKG,seg=64)
for a in(1,3,5,7): c,s=cos(a*pi/4),sin(a*pi/4); m.stab((c*1.2,s*1.2,Z0-.12),(c*3.75,s*3.75,Z0-.12),.07,LACKG,8); m.stab((c*1.2,s*1.2,Z0-1.8),(c*3.3,s*3.3,Z0-.14),.055,LACKG,8)
fertig('SM_G_Galerie',m)
# ---- Kabine, dreht sich mit dem Ausleger
m=M(); X0,X1,XG,Y0,Y1,ZD=-.6,2.9,1.5,4.05,6.05,.3
m.box(((X0+XG)/2,5.05,Z0-.05),(XG-X0,2,.1),EISEN,.01)
for i in range(9): m.box((X0+.12+i*.23,5.05,Z0+.004),(.03,1.86,.012),EISEN2,0)
scheibe(m,((XG+X1)/2,5.05,Z0-.03),(X1-XG-.06,1.9,.03))
for y in(Y0+.03,Y1-.03): m.box(((XG+X1)/2,y,Z0-.04),(X1-XG,.08,.1),LACKG,.01)
m.box((X1-.03,5.05,Z0-.04),(.08,2,.1),LACKG,.01); m.box((XG,5.05,Z0-.03),(.07,1.9,.08),WARN,.01)
for i in range(8): m.box((XG,4.2+i*.24,Z0+.012),(.075,.1,.01),GUMMI,0)
m.box(((X0+X1)/2,5.05,ZD+.05),(X1-X0+.3,2.25,.1),LACKG,.04); m.box(((X0+X1)/2,5.05,ZD-.02),(X1-X0-.1,1.9,.04),INNEN,0)
for x in(X0,X1): # Pfosten
    for y in(Y0,Y1): m.box((x,y,(Z0+ZD)/2),(.08,.08,ZD-Z0),LACKG,.012)
for y in(Y0,Y1): m.box((XG,y,(Z0+ZD)/2),(.07,.07,ZD-Z0),LACKG,.012)
m.box((.45,Y0,(Z0+ZD)/2),(.07,.07,ZD-Z0),LACKG,.012); m.box((-.45,Y0,(Z0+ZD)/2),(.07,.07,ZD-Z0),LACKG,.012)
B=-1.22 # Bruestung
def wand(c,g): nagelbrett(m,c,g,LACKG,.013)
wand(((X0+XG)/2,Y1,(Z0+B)/2),(XG-X0,.05,B-Z0)); wand((X0,5.05,(Z0+B)/2),(.05,2,B-Z0)); wand(((.45+XG)/2,Y0,(Z0+B)/2),(XG-.45,.05,B-Z0))
scheibe(m,((X0+XG)/2,Y1,(B+ZD)/2),(XG-X0-.08,.02,ZD-B)); scheibe(m,(X0,5.05,(B+ZD)/2),(.02,1.9,ZD-B)); scheibe(m,((.45+XG)/2,Y0,(B+ZD)/2),(XG-.45-.08,.02,ZD-B))
for y in(Y0,Y1): scheibe(m,((XG+X1)/2,y,(Z0+ZD)/2),(X1-XG-.08,.02,ZD-Z0-.1))
scheibe(m,(X1,5.05,(Z0+ZD)/2),(.02,1.9,ZD-Z0-.1))
for y in(Y0,Y1): m.box(((X0+X1)/2 if y==Y1 else (.45+X1)/2,y,ZD-.03),(X1-X0 if y==Y1 else X1-.45,.07,.08),LACKG,.01)
m.box((X1,5.05,ZD-.03),(.07,2,.08),LACKG,.01); m.box((X1+.02,5.05,Z0+.18),(.06,2,.07),LACKG,.01); m.stab((X1+.04,5.5,Z0+.2),(X1+.04,5.75,Z0+1.0),.012,GUMMI,6); m.box((X1+.03,5.75,Z0+1.02),(.015,.03,.5),GUMMI,0,(.3,0,0))
# offene Tuer mit Fenster und Griff
m.box((-.5,4.5,(Z0+B)/2+.03),(.04,.82,B-Z0-.06),LACKR,.01); scheibe(m,(-.5,4.5,-.5),(.015,.74,1.3)); m.box((-.5,4.5,.2),(.04,.82,.06),LACKR,.01)
for y in(4.11,4.89): m.box((-.5,y,(Z0+.23)/2),(.04,.05,.23-Z0-.05),LACKR,.01)
m.stab((-.44,4.8,-1.15),(-.44,4.8,-.9),.016,MESS,8)
# Bruecke zur Galerie und Reling
m.box((0,3.92,Z0-.02),(.86,.36,.04),EISEN2,0)
def pol(r,a,z): return (r*cos(a),r*sin(a),z)
g0=.62/3.8; W=[pi/2+g0+(2*pi-2*g0)*i/52 for i in range(53)]
for a,b in zip(W,W[1:]):
    for z,r in((.95,.03),(.63,.018),(.33,.018)): m.stab(pol(3.8,a,Z0+z),pol(3.8,b,Z0+z),r,WARN,8)
    m.stab(pol(3.8,a,Z0+.07),pol(3.8,b,Z0+.07),.035,LACKG,6)
for i,a in enumerate(W):
    if i%2==0: m.stab(pol(3.8,a,Z0+.05),pol(3.8,a,Z0+.95),.024,WARN,8)
    if i%4==0: m.zyl(pol(3.8,a,Z0+.03),.045,.05,GUMMI,seg=10,bev=0)
for s in(-1,1):
    for z in(.33,.63,.95): m.stab((s*.6,3.75,Z0+z),(s*.5,4.03,Z0+z),.022,WARN,8)
# Traeger zum Drehkranz
for x in(-.35,1.05):
    m.box((x,3.6,.76),(.2,5.1,.2),LACKG,.02); m.box((x,3.6,.86),(.28,5.1,.03),LACKG,0)
    for y in(4.3,5.8): m.stab((x,y,ZD+.08),(x,y,.7),.05,EISEN,10); schraube(m,(x,y,ZD+.12),.09)
m.stab((X1+.05,4.35,ZD-.02),(X1+.18,4.35,ZD-.1),.07,EISEN,12); m.ball((X1+.2,4.35,ZD-.11),.07,LICHT,mat=1,sub=2); m.stab((X1+.05,5.75,ZD-.02),(X1+.18,5.75,ZD-.1),.07,EISEN,12); m.ball((X1+.2,5.75,ZD-.11),.07,LICHT,mat=1,sub=2)
m.ball((0,5.05,ZD+.17),.09,hx('FF8A2A'),mat=1,sub=2); m.zyl((1,5.6,ZD+.2),.09,.3,MESS,'X',r2=.04,seg=14)
# Sitz
C=5.05; m.zyl((1.0,C,Z0+.03),.26,.05,EISEN,seg=20); m.zyl((1.0,C,Z0+.22),.07,.36,EISEN2,seg=14); m.box((1.0,C,Z0+.46),(.5,.5,.12),LEDER,.05); m.box((.76,C,Z0+.84),(.11,.48,.66),LEDER,.05,(0,-.12,0)); m.box((.72,C,Z0+1.24),(.09,.28,.15),LEDER,.04,(0,-.12,0))
for i in(-1,0,1): m.box((1.0,C+i*.14,Z0+.522),(.44,.012,.008),hx('2E1B13'),0)
for s in(-1,1): # Pulte links und rechts vom Sitz
    y=C+s*.46; m.box((1.36,y,Z0+.36),(.5,.26,.72),LACKT,.03); m.box((1.36,y,Z0+.735),(.56,.31,.035),EISEN,.01); m.zyl((1.44,y,Z0+.76),.075,.03,GUMMI,seg=18); m.zyl((1.44,y,Z0+.78),.05,.03,GUMMI,seg=18)
    for i in range(6): p=(1.16+(i%2)*.07,y-.09+(i//2)*.09,Z0+.76); m.zyl(p,.022,.02,(GRN,LACKR,LICHT,WARN,GRN,LACKB)[i],seg=12,bev=0,mat=1 if i<3 else 0)
    for i in range(3): m.box((1.58,y-.08+i*.08,Z0+.765),(.05,.03,.03),(LACKR,INNEN,INNEN)[i],.004,(0,.3,0))
    m.box((1.615,y,Z0+.45),(.01,.18,.3),EISEN2,0)
m.zyl((1.27,C-.55,Z0+.78),.045,.05,LACKR,seg=16) # Notaus
m.box((1.75,C,Z0+.03),(.02,.02,.02),EISEN,0)
for s in(-1,1): m.box((1.62,C+s*.13,Z0+.1),(.24,.11,.025),GUMMI,.01,(0,-.45,0))
# Instrumente links vorn, Lampe, Loescher, Thermoskanne, Bild
m.stab((XG+.02,5.86,Z0),(XG+.02,5.86,Z0+.95),.03,EISEN,10); m.box((XG+.0,5.8,Z0+1.08),(.09,.36,.3),LACKT,.02)
for i,y in enumerate((5.72,5.88)): m.zyl((XG-.055,y,Z0+1.12),.065,.03,MESS,'X',seg=20,bev=.004); m.zyl((XG-.074,y,Z0+1.12),.055,.008,hx('F5EEDC'),'X',seg=20,bev=0); m.box((XG-.08,y,Z0+1.135),(.004,.008,.05),LACKR,0,((-.6,.9)[i],0,0))
for i in range(4): m.ball((XG-.05,5.68+i*.08,Z0+.98),.014,(GRN,GRN,LICHT,LACKR)[i],mat=1,sub=1)
m.box((.6,5.05,ZD-.05),(.5,.16,.03),LICHT,.005,mat=1); m.zyl((-.42,5.8,Z0+.36),.075,.4,LACKR,seg=16); m.zyl((-.42,5.8,Z0+.6),.03,.08,GUMMI,seg=10)
m.zyl((1.2,5.9,B+.17),.045,.24,LACKT,seg=14); m.zyl((1.2,5.9,B+.31),.035,.05,INNEN,seg=14); m.box(((X0+XG)/2,Y1-.07,B+.03),(XG-X0-.1,.14,.03),HOLZ2,.005)
m.box((X0+.04,5.2,B-.35),(.015,.5,.36),HOLZ2,0); m.box((X0+.05,5.2,B-.35),(.012,.44,.3),hx('A9D3E6'),0); m.box((X0+.058,5.2,B-.44),(.008,.18,.05),hx('7A5A3A'),0); m.box((X0+.058,5.2,B-.36),(.008,.08,.14),hx('7A5A3A'),0); m.box((X0+.058,5.2,B-.26),(.008,.025,.1),hx('7A5A3A'),0)
m.stab((2.38,4.43,ZD),(2.38,4.43,-.34),.025,EISEN,10); m.ball((2.38,4.43,-.34),.045,EISEN,sub=2)
fertig('SM_G_Kabine',m)
# ---- Monitor, Schirm zeigt nach +X. In Unreal ist links am Schirm +Y
m=M(); m.box((-.03,0,0),(.08,.88,.62),hx('24272C'),.02); m.box((.013,0,0),(.008,.82,.56),hx('0B1A22'),0); m.ring((.018,.27,.075),.115,.003,hx('2F7F8E'),'X',mat=1,seg=48); m.ring((.018,.27,.075),.06,.002,hx('1F5560'),'X',mat=1,seg=40)
for i in range(5): m.box((.018,-.12,-.16+i*.095),(.002,.47,.0025),hx('1F5560'),0,mat=1)
for i in range(6): m.box((.018,-.34+i*.0889,.03),(.002,.0025,.38),hx('1F5560'),0,mat=1)
m.box((.018,.135,0),(.003,.004,.52),hx('2F7F8E'),0,mat=1); m.ball((.016,.4,-.27),.008,GRN,mat=1,sub=1); fertig('SM_G_Monitor',m)
for n,f in(('Gelb','FFC22E'),('Weiss','F4F7F8'),('Rot','FF4A32'),('Blau','58A8FF'),('Gruen','55F07A')): m=M(); m.box((0,0,0),(1,1,1),hx(f),0,mat=1); fertig('SM_G_MW'+n,m)
m=M(); m.stab((0,0,0),(0,0,.2),.014,STAHL,10); m.ball((0,0,.23),.045,GUMMI,(1,1,1.25),sub=3); m.zyl((0,0,.268),.014,.015,LACKR,seg=10,bev=0); fertig('SM_G_KHebel',m)
q0=open('D:/BuildTheEiffel/Modelle/modelle.py',encoding='utf8').read(); i=q0.index('# ---------------------------------------------------------------- Ausgabe'); j=q0.index("print('FARBE'"); exec(q0[i:j]); print('GERAETE',{o.name:sum(len(p.vertices)-2 for p in o.data.polygons) for o in L}); print('FERTIG kabine')
