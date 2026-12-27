# Alle Geraeusche und die Akkordeonmusik, selbst gerechnet und selbst komponiert. Mono 44,1 kHz, Musik stereo
import numpy as np, wave, sys
R=44100; Z='D:/BuildTheEiffel/Modelle/ton/'; rng=np.random.default_rng(1887); TAU=2*np.pi
def t(d): return np.arange(int(d*R))/R
def rausch(n): return rng.standard_normal(n)
def filt(x,lo=0,hi=1e9,k=2.):
    X=np.fft.rfft(x); f=np.fft.rfftfreq(len(x),1/R); g=np.ones_like(f)
    if lo>0: g/=1+(lo/np.maximum(f,1e-3))**(2*k)
    if hi<R/2: g/=1+(f/hi)**(2*k)
    return np.fft.irfft(X*g,len(x))
def hall(x,d=1.2,mix=.2,hi=5000):
    n=int(d*R); e=rausch(n)*np.exp(-t(d)[:n]*6.9/d); e=filt(e,150,hi); e/=np.sqrt((e**2).sum()); m=len(x)+n; y=np.fft.irfft(np.fft.rfft(x,m)*np.fft.rfft(e,m),m); a=np.zeros(m); a[:len(x)]=x; return a+mix*y
def moden(d,fs,amp,ab,v=.004):
    T=t(d); y=np.zeros_like(T)
    for f,a,q in zip(fs,amp,ab): y+=a*np.sin(TAU*f*(1+rng.uniform(-v,v))*T+rng.uniform(0,6))*np.exp(-T*q)
    return y*np.minimum(1,T*3000)
def stoss(d,lo,hi,ab,an=.001): T=t(d); return filt(rausch(len(T)),lo,hi)*np.exp(-T*ab)*np.minimum(1,T/an)
def leg(y,x,o,g=1.):
    i=int(o*R); n=min(len(x),len(y)-i)
    if n>0: y[i:i+n]+=x[:n]*g
def norm(x,p=.8): return x*(p/np.max(np.abs(x)))
def sicher(n,x,p=.8,aus=.02):
    x=np.asarray(x,float); 
    if x.ndim==1: x=x[:,None]
    x=x-x.mean(0); x=norm(x,p)
    if aus: k=int(aus*R); x[-k:]*=np.linspace(1,0,k)[:,None]
    with wave.open(Z+n+'.wav','wb') as w: w.setnchannels(x.shape[1]); w.setsampwidth(2); w.setframerate(R); w.writeframes((np.clip(x,-1,1)*32767).astype('<i2').tobytes())
    print('KLANG %-16s %6.1f s  mittel %.3f'%(n,len(x)/R,np.sqrt((x**2).mean())))
def rund(x,k=.6): # Ende nahtlos in den Anfang blenden
    m=int(k*R); a=np.sqrt(np.linspace(0,1,m)); y=x[:-m].copy(); y[:m]=x[:m]*a+x[-m:]*a[::-1]; return y
# ------------------------------------------------------------ einzelne Geraeusche
def einzeln():
    for v in range(4): # Niethammer auf gluehendem Eisen und Amboss
        f0=rng.uniform(690,860); y=moden(.9,[f0,f0*1.58,f0*2.72,f0*3.94,f0*5.4,f0*7.1],[.5,.6,.5,.35,.22,.12],[13,11,14,19,27,38]); y+=1.1*stoss(.9,900,7000,95); y+=.8*moden(.9,[118,176],[1,.6],[42,50]); sicher('hammer%d'%v,hall(y,.5,.12))
    for v in range(4): # Schaufel in Kies und Erde
        d=.62; T=t(d); h=np.exp(-((T-.13)/.075)**2); y=filt(rausch(len(T)),500,5200)*h; k=(rng.random(len(T))<.012)*rng.uniform(-1,1,len(T)); y+=filt(k,700,6500)*9*h; y+=.5*moden(d,[1450,2310,3420],[.3,.25,.15],[28,33,40])*.5
        w=filt(rausch(len(T)),200,2600)*np.exp(-((T-.42)/.05)**2); y=y+.8*w+1.2*stoss(d,60,240,30); sicher('schaufel%d'%v,y,.7)
    for v in range(4): # Spitzhacke im Fels, danach rieselt es
        f0=rng.uniform(1900,2500); y=moden(.95,[f0,f0*1.41,f0*2.2],[.35,.3,.2],[34,40,55])+1.5*stoss(.95,300,4200,48)+1.0*stoss(.95,70,320,32)
        for _ in range(9): leg(y,moden(.06,[rng.uniform(1200,3600)],[1],[95]),rng.uniform(.12,.6),rng.uniform(.04,.16))
        sicher('hacke%d'%v,hall(y,.6,.15))
    for n,lo,hi,ab,ko in (('sand',380,4200,30,.010),('gras',900,6500,26,.004),('metall',250,3500,40,0)):
        for v in range(4):
            y=filt(rausch(int(.3*R)),lo,hi)*np.exp(-((t(.3)-.045)/.03)**2)+.6*filt(rausch(int(.3*R)),lo,hi*.7)*np.exp(-((t(.3)-.13)/.035)**2)
            if ko: y+=filt((rng.random(len(y))<ko)*rng.uniform(-1,1,len(y)),1200,7000)*4*np.exp(-t(.3)*12)
            y+=.9*stoss(.3,55,180,45)
            if n=='metall': f=rng.uniform(300,380); y=.5*y+moden(.3,[f,f*2.3,f*3.9,f*6.1],[.8,.6,.35,.2],[16,20,26,34])
            sicher('schritt_%s%d'%(n,v),y,.5)
    for v in range(3): # Steine poltern auf die Ladeflaeche
        y=np.zeros(int(.9*R))
        for _ in range(7): f=rng.uniform(140,260); leg(y,moden(.25,[f,f*2.4,f*4.3,1700],[1,.6,.3,.12],[30,34,45,70])+.7*stoss(.25,300,2800,60),rng.uniform(0,.4),rng.uniform(.4,1))
        sicher('laden%d'%v,y,.7)
    y=np.zeros(int(1.1*R)); leg(y,stoss(.3,80,900,26)+moden(.3,[96,210,420],[1,.6,.3],[20,26,32]),.0); leg(y,moden(.2,[1250,2100,3300],[.4,.3,.2],[45,50,60]),.03,.6); sicher('tuer',hall(y,.35,.1))
    y=np.zeros(int(.75*R)); T=t(.42); h=sum(np.sign(np.sin(TAU*f*T))*a for f,a in ((392,.5),(494,.45))); leg(y,filt(h,350,3200)*np.minimum(1,T*60)*np.minimum(1,(.42-T)*40),0); sicher('hupe',y,.6)
    y=np.zeros(int(1.6*R)); 
    for i in range(6): leg(y,moden(.3,[620+60*i,1700,2900],[.6,.4,.3],[30,36,45])+.6*stoss(.3,600,5000,70),.09*i,.6)
    leg(y,moden(.9,[72,131,240,407],[1.2,.8,.5,.3],[9,11,15,20])+stoss(.9,60,700,20),.6,1.2); sicher('bauen',hall(y,.7,.15))
    y=np.zeros(int(1.5*R))
    for i in range(12): leg(y,moden(.35,[rng.uniform(300,900),rng.uniform(1000,2600)],[.7,.4],[20,28])+.6*stoss(.35,200,3000,35),rng.uniform(0,.7),rng.uniform(.3,.9))
    sicher('abriss',hall(y,.6,.15))
    y=moden(2.6,[58,103,171,262,398,611],[1.4,1.1,.8,.55,.35,.2],[2.6,3,3.8,5,7,10])+1.4*stoss(2.6,80,1500,22); leg(y,moden(1.2,[840,1330,2240],[.4,.3,.2],[8,10,14]),.05); sicher('grossteil',hall(y,1.6,.3))
    y=np.zeros(int(1.2*R)); 
    for i in range(3): leg(y,moden(.6,[510+90*i,1290,2210,3380],[.6,.5,.3,.2],[14,17,22,30])+.5*stoss(.6,900,6000,80),.11*i,.9)
    sicher('haken',hall(y,.7,.18))
    # Feuerwerk
    for v in range(3):
        d=2.6; T=t(d); y=1.6*stoss(d,30,240,4.5,.002)+1.0*stoss(d,120,1800,9,.001); y+=filt((rng.random(len(T))<.0035)*rng.uniform(-1,1,len(T)),1500,9000)*7*np.exp(-((T-.75)/.4)**2); sicher('knall%d'%v,hall(y,2.4,.5,2500),.85)
    T=t(1.3); f=900+1500*T/1.3; y=np.sin(TAU*np.cumsum(f)/R+3*np.sin(TAU*23*T))*.3+filt(rausch(len(T)),1400,7000)*.5; sicher('rakete',y*np.minimum(1,T*8)*(1-T/1.3)**.6,.4)
    # Jubel: viele Stimmen mit gleitenden Vokalen, dazu Klatschen
    d=6.5; T=t(d); y=np.zeros(len(T))
    for i in range(70):
        g=rng.uniform(130,330); o=rng.uniform(0,1.1); L=rng.uniform(1.2,4.2); u=np.clip((T-o)/L,0,1); f=g*(1+.45*np.sin(np.pi*np.minimum(1,u*1.3)))*(1+.012*np.sin(TAU*rng.uniform(4,6.5)*T+i)); ph=TAU*np.cumsum(f)/R; F1=rng.uniform(620,820); F2=rng.uniform(1100,1500); s=np.zeros(len(T))
        for h in range(1,13): fh=f*h; s+=np.sin(h*ph)*(np.exp(-((fh-F1)/170)**2)+.55*np.exp(-((fh-F2)/230)**2)+.05)/h**.35
        y+=s*np.sin(np.pi*u)**.7*rng.uniform(.4,1)
    y=norm(y,.7)+filt(rausch(len(T)),700,2600)*.05*np.sin(np.pi*T/d)
    for i in range(520): o=np.clip(rng.normal(2.9,1.6),.2,d-.1); leg(y,stoss(.05,900,rng.uniform(2200,5000),130),o,rng.uniform(.03,.12))
    sicher('jubel',hall(y,1.6,.28),.75,.4)
    T=t(.5); y=stoss(.5,1500,8000,13,.03)*.8; leg(y,moden(.3,[1900,3100],[.5,.3],[22,30]),.18); sicher('schnitt',y,.6)
# ------------------------------------------------------------ Schleifen
def schleifen():
    # Entenmotor: luftgekuehlter Zweizylinder-Boxer, 12 Umdrehungen je Sekunde im Leerlauf
    d=4.6; T=t(d); y=np.zeros(len(T)); u=12.; n=0; o=.02
    while o<d-.1:
        k=n%2; leg(y,moden(.1,[78,132+12*k,236,390],[1,.75,.45,.25],[34,40,48,60],.03)+.55*stoss(.1,150,1700,55),o,rng.uniform(.82,1)*(1 if k else .88)); leg(y,stoss(.03,2200,6500,190),o+.012,.12); n+=1; o+=1/u*(1+rng.normal(0,.012))
    y+=filt(rausch(len(T)),900,3600)*.03*(1+.4*np.sin(TAU*u*T)); y+=.10*np.sin(TAU*u*9*T+.5*np.sin(TAU*u*T)); sicher('schleife_motor',rund(y,.25),.7,0)
    d=9; T=t(d); y=filt(rausch(len(T)),30,260)*1.6*(1+.25*filt(rausch(len(T)),0,2)*40)+filt(rausch(len(T)),300,1500)*.25; y+=filt((rng.random(len(T))<.0005)*rng.uniform(-1,1,len(T)),900,5000)*8; sicher('schleife_ofen',rund(y),.7,0)
    d=6.6; y=filt(rausch(int(d*R)),60,300)*.12 # Werkhalle: Presse, Walze, Dampf
    for i in range(6): o=.1+i*1.0; leg(y,moden(.7,[88,152,311,743,1490],[1.2,.9,.5,.3,.18],[11,13,17,23,30])+.8*stoss(.7,300,3500,40),o); leg(y,stoss(.45,2500,8000,9,.04),o+.42,.28); leg(y,moden(.2,[910,1720],[.4,.3],[30,36]),o+.62,.5)
    y=np.concatenate([y[:int(6*R)],y[:int(.6*R)]]); sicher('schleife_werk',rund(y,.6),.75,0)
    d=5; T=t(d); y=filt(rausch(len(T)),120,900)*.35
    for i in range(int(d*9)): leg(y,moden(.12,[rng.uniform(380,460),rng.uniform(900,1100)],[.6,.35],[38,46])+.4*stoss(.12,500,3000,60),i/9.,rng.uniform(.3,.6))
    sicher('schleife_band',rund(y,.4),.6,0)
    d=5; T=t(d); y=sum(a*np.sin(TAU*f*T+.15*np.sin(TAU*3.*T)) for f,a in ((98,.6),(196,.5),(294,.3),(490,.18),(784,.12),(1176,.06)))+filt(rausch(len(T)),700,3500)*.14*(1+.5*np.sin(TAU*11*T)); sicher('schleife_kran',rund(y,1.),.55,0)
    d=16; T=t(d); b=.55+.45*np.sin(TAU*T/8+1)*np.sin(TAU*T/5.33); y=filt(rausch(len(T)),90,520)*(.5+b)+filt(rausch(len(T)),500,1800)*.28*np.maximum(0,b); sicher('schleife_wind',rund(y,1.5),.6,0)
    d=26; y=np.zeros(int(d*R)) # Voegel im Park: Amsel, Meise, Spatz
    def ruf(f0,f1,l,tr=0,h=.15): S=t(l); f=np.linspace(f0,f1,len(S))*(1+tr*np.sin(TAU*28*S)); p=TAU*np.cumsum(f)/R; return (np.sin(p)+h*np.sin(2*p))*np.sin(np.pi*S/l)**.8
    for i in range(9): # Amselstrophe
        o=rng.uniform(0,d-3); g=rng.uniform(.15,.5)
        for j in range(rng.integers(4,8)): l=rng.uniform(.09,.24); leg(y,ruf(rng.uniform(1700,2900),rng.uniform(1700,3000),l,rng.choice([0,0,.04])),o,g); o+=l+rng.uniform(.02,.09)
    for i in range(10):
        o=rng.uniform(0,d-2); g=rng.uniform(.08,.3)
        for j in range(rng.integers(3,6)): leg(y,ruf(4400,4300,.1),o,g); leg(y,ruf(3500,3450,.13),o+.13,g); o+=.32
    for i in range(46): leg(y,ruf(rng.uniform(3000,3600),rng.uniform(3900,4700),rng.uniform(.04,.08),.03),rng.uniform(0,d-.2),rng.uniform(.05,.22))
    sicher('schleife_voegel',rund(hall(y,1.3,.35)[:int(d*R)],1.),.5,0)
    d=18; T=t(d); y=filt(rausch(len(T)),50,420)*.7*(1+.3*np.sin(TAU*T/9)) # ferne Stadt: Rauschen, Glocke, Hufe
    for k in range(3):
        for o in np.arange(2.+k*4,2.+k*4+.1,1): leg(y,moden(3.5,[392,470,588,784,1180],[.5,.4,.35,.25,.12],[1.2,1.5,1.9,2.6,3.6]),o,.11)
    for i in range(24): leg(y,stoss(.06,500,1600,75),9+i*.21+(i%2)*.03,.35*np.sin(np.pi*i/24))
    sicher('schleife_stadt',rund(y,1.5),.5,0)
    d=14; T=t(d); y=filt(rausch(len(T)),40,190)*.5 # tief im Schacht: Grollen und Tropfen
    for i in range(13): f=rng.uniform(900,1900); S=t(.12); leg(y,np.sin(TAU*np.cumsum(f*(1+.5*S/.12))/R)*np.exp(-S*42),rng.uniform(0,d-1),rng.uniform(.15,.5))
    sicher('schleife_schacht',rund(hall(y,2.8,.7,3500)[:int(d*R)],1.),.55,0)
    d=9; T=t(d); y=filt(rausch(len(T)),250,1500)*.4*(1+.2*np.sin(TAU*.7*T)) # Festplatz: Gemurmel
    for i in range(150): o=rng.uniform(0,d-.4); g=rng.uniform(110,260); S=t(rng.uniform(.1,.3)); f=g*(1+rng.uniform(-.2,.2)*S*4); F=rng.uniform(450,900); p=TAU*np.cumsum(f)/R; leg(y,sum(np.sin(h*p)*np.exp(-((h*g-F)/220)**2) for h in range(1,9))*np.abs(np.sin(np.pi*S/S[-1]))**.6,o,rng.uniform(.05,.25))
    sicher('schleife_menge',rund(hall(y,1.2,.3)[:int(d*R)],1.),.55,0)
# ------------------------------------------------------------ Akkordeon
HT={'c':0,'d':2,'e':4,'f':5,'g':7,'a':9,'b':11}
def ton(s): n=HT[s[0]]; r=s[1:]; n+=1 if 's' in r else -1 if 'b' in r else 0; return n+12*(int(r[-1])+1)
AK={'':(0,4,7),'m':(0,3,7),'7':(0,4,10),'d':(0,3,6)}
def zunge(f,d,schweb,hell,ph=0):
    T=t(d); y=np.zeros(len(T)); beb=1+.0012*np.sin(TAU*5.1*T+ph)
    for c,g in schweb:
        fr=f*2**(c/1200.); p=TAU*np.cumsum(fr*beb)/R+rng.uniform(0,6)
        for h in range(1,min(26,int(9500/fr))+1): y+=g*np.sin(h*p+h*h*.21)*(h**-.72)*np.exp(-h*fr/hell)*(1.25 if h in(3,5) else 1)
    return y
def note(f,d,g,musette=True,hell=2200):
    L=d+.09; y=zunge(f,L,((0,1),(9,.6)) if musette else ((0,1),(1200,.4)),hell,rng.uniform(0,6)); T=t(L)[:len(y)]; h=np.minimum(1,T/.028)*np.clip((L-T)/.09,0,1)*(1+.10*np.sin(np.pi*np.minimum(1,T/max(d,.01)))); y*=h*g; k=stoss(.02,1500,5000,250)*.05*g; y[:len(k)]+=k; return y
def stueck(name,bpm,schl,teile,ablauf,tief=0,saat=1):
    global rng; rng=np.random.default_rng(saat); a=30./bpm; ges=sum(len(teile[p.strip("+'")][0]) for p in ablauf)*schl*2*a+4; Re=np.zeros(int(ges*R)); Li=np.zeros_like(Re); Ba=np.zeros_like(Re); o=0.; nn=0
    for teil in ablauf:
        akk,mel=teile[teil.strip("+'")]; terz='+' in teil; oktav="'" in teil
        for i,(ch,m) in enumerate(zip(akk,mel)):
            r=ch.rstrip('m7d'); art=ch[len(r):]; g=36+HT[r[0].lower()]+(1 if '#' in r else -1 if 'b' in r else 0); g+=tief; g=g+12 if g<31 else g if g<43 else g-12; dyn=.82+.18*np.sin(np.pi*(i%8)/7)
            for s in range(schl):
                x=o+s*2*a+rng.normal(0,.004)
                if s==0: 
                    b=g+(7 if i%2 and akk[i-1]==ch else 0); leg(Ba,note(440*2**((b-69)/12),a*1.3,.34*dyn,False,1100),x); pass
                else: 
                    for iv in AK[art]: n=g+24+iv; n-=12 if n>67 else 0; leg(Li,note(440*2**((n-69)/12),a*.72,.13*dyn,False,1500),x)
            x=o; tk=m.split(); ziel=[ton_+0 for ton_ in ()]
            for n,l in zip(tk[::2],tk[1::2]):
                l=float(l); 
                if n!='r':
                    p=ton(n)+tief; d=l*a; dd=d*.93; v=dyn*(1.08 if x-o<.01 else .96)*rng.uniform(.94,1.04); xs=x+rng.normal(0,.005)
                    if l>=2 and rng.random()<.14: leg(Re,note(440*2**((p+1-69)/12),.045,.5*v),xs); xs+=.05; dd-=.05
                    elif l>=2 and rng.random()<.08: leg(Re,note(440*2**((p-69)/12),.05,.6*v),xs); leg(Re,note(440*2**((p+2-69)/12),.05,.6*v),xs+.055); xs+=.11; dd-=.11
                    leg(Re,note(440*2**((p-69)/12),max(.05,dd),v),max(0,xs))
                    if False:
                        q=[c for c in range(p-9,p-2) if (c-g)%12 in [z%12 for z in AK[art]]]
                        if q: leg(Re,note(440*2**((q[-1]-69)/12),max(.05,dd),.5*v),max(0,xs))
                x+=l*a
            o+=schl*2*a
    def raum(x,s): 
        global rng; rng=np.random.default_rng(s); return hall(x,1.5,.24,4200)
    n=len(Re); L=raum(Re*.5+Li*.62,3)[:n]+raum(Ba*.62,5)[:n]; Rr=raum(Re*.62+Li*.45,4)[:n]+raum(Ba*.62,6)[:n]; y=np.stack([L,Rr],1); y=np.tanh(norm(y,1.25)); sicher(name,y,.8,1.5)
def musik():
    A=("Am Am E7 E7 E7 E7 Am Am Am A7 Dm Dm Am E7 Am Am".split(),"""e5 2 ds5 1 e5 1 c6 2|b5 2 a5 4|e5 2 ds5 1 e5 1 b5 2|a5 2 gs5 4|d5 2 cs5 1 d5 1 b5 2|gs5 2 e5 4|c5 1 e5 1 a5 1 c6 1 b5 1 a5 1|e5 5 r 1|e5 2 ds5 1 e5 1 c6 2|cs6 2 a5 1 g5 1 e5 2|f5 1 a5 1 d6 2 c6 1 b5 1|a5 2 f5 4|e5 1 a5 1 c6 2 b5 1 a5 1|gs5 1 b5 1 e6 2 d6 1 b5 1|a5 2 e5 1 c5 1 a4 2|a4 4 r 2""".split('|'))
    B=("C C G7 G7 G7 G7 C C C C7 F Fm C G7 C E7".split(),"""g5 3 e5 1 g5 1 c6 1|e6 4 d6 1 c6 1|b5 3 g5 1 b5 1 d6 1|f6 4 e6 1 d6 1|d6 1 cs6 1 d6 1 b5 1 g5 1 f5 1|e5 1 f5 1 g5 1 a5 1 b5 1 d6 1|c6 2 g5 1 e5 1 g5 2|c6 4 r 2|g5 3 e5 1 g5 1 c6 1|bb5 2 e6 2 d6 1 c6 1|a5 1 c6 1 f6 2 e6 1 d6 1|c6 2 ab5 4|g5 1 c6 1 e6 2 d6 1 c6 1|b5 1 d6 1 g6 2 f6 1 d6 1|c6 2 g5 2 e5 2|e5 1 gs5 1 b5 1 d6 1 b5 1 gs5 1""".split('|'))
    C=("F F C C G7 G7 C C F Fd C A7 Dm G7 C E7".split(),"""a5 1 c6 1 f6 1 c6 1 a5 1 c6 1|f6 2 e6 1 f6 1 d6 2|g5 1 c6 1 e6 1 c6 1 g5 1 c6 1|e6 2 ds6 1 e6 1 c6 2|b5 1 d6 1 f6 1 d6 1 b5 1 g5 1|a5 1 b5 1 c6 1 d6 1 e6 1 f6 1|e6 2 c6 1 g5 1 e5 2|g5 4 r 2|a5 1 c6 1 f6 1 c6 1 a5 1 c6 1|gs5 1 b5 1 d6 1 f6 1 d6 1 b5 1|c6 1 e6 1 g6 2 e6 2|cs6 1 e6 1 g6 2 e6 2|f6 1 e6 1 d6 1 a5 1 f5 2|b5 1 a5 1 g5 1 f6 1 d6 1 b5 1|c6 4 r 2|e5 2 gs5 2 b5 2""".split('|'))
    stueck('musik_marsfeld',156,3,dict(A=A,B=B,C=C),['B','C','B','A','C','B'],tief=-3,saat=11)
    A=("G G D7 D7 Am D7 G G G G7 C Cm G D7 G G".split(),"""d5 4 e5 1 d5 1|b5 5 a5 1|a5 4 g5 1 fs5 1|c6 5 b5 1|a5 2 e5 2 a5 2|c6 2 b5 2 a5 2|b5 6|g5 4 r 2|d5 4 e5 1 d5 1|b5 3 c6 1 d6 2|e6 4 d6 1 c6 1|c6 2 g5 2 eb5 2|d5 2 g5 2 b5 2|a5 3 b5 1 a5 1 fs5 1|g5 6|g5 3 r 3""".split('|'))
    B=("Em Em B7 B7 B7 B7 Em Em Am Am G G A7 A7 D7 D7".split(),"""g5 3 fs5 1 e5 2|b5 4 g5 2|fs5 3 e5 1 ds5 2|b5 6|a5 3 g5 1 fs5 2|ds5 2 fs5 2 a5 2|g5 3 fs5 1 g5 1 a5 1|e5 5 r 1|c6 3 b5 1 a5 2|e6 4 c6 2|b5 3 a5 1 g5 2|d6 4 b5 2|cs6 3 b5 1 a5 2|g5 2 a5 2 cs6 2|d6 4 c6 1 b5 1|a5 3 d5 1 e5 1 fs5 1""".split('|'))
    stueck('musik_seine',104,3,dict(A=A,B=B),['A','B','A+','B+',"A'"],tief=-3,saat=23)
    A=("Dm Dm A7 A7 A7 A7 Dm Dm D7 D7 Gm Gm Dm A7 Dm Dm".split(),"""d5 1 f5 1 a5 1 d6 1|cs6 1 d6 1 a5 2|e5 1 g5 1 bb5 1 a5 1|gs5 1 a5 1 e5 2|cs5 1 e5 1 g5 1 bb5 1|a5 1 g5 1 f5 1 e5 1|f5 1 e5 1 f5 1 a5 1|d5 3 r 1|fs5 1 a5 1 c6 1 d6 1|eb6 1 d6 1 c6 1 a5 1|bb5 1 a5 1 bb5 1 d6 1|g5 3 r 1|a5 1 d6 1 f6 1 d6 1|e6 1 cs6 1 a5 1 g5 1|f5 1 e5 1 d5 1 a4 1|d5 3 r 1""".split('|'))
    B=("F F C7 C7 C7 C7 F F F F7 Bb Bbm F C7 F A7".split(),"""a5 2 c6 1 a5 1|f5 1 a5 1 c6 2|bb5 2 g5 1 bb5 1|e5 1 g5 1 c6 2|d6 1 c6 1 bb5 1 a5 1|g5 1 a5 1 bb5 1 g5 1|a5 1 gs5 1 a5 1 c6 1|f5 3 r 1|a5 2 c6 1 a5 1|eb6 1 d6 1 c6 1 a5 1|bb5 1 d6 1 f6 2|f6 1 db6 1 bb5 2|c6 1 f6 1 a6 1 f6 1|e6 1 d6 1 c6 1 bb5 1|a5 1 c6 1 f5 2|e5 1 g5 1 a5 1 cs6 1""".split('|'))
    stueck('musik_montmartre',114,2,dict(A=A,B=B),['B','A','B','B','A','B'],tief=-3,saat=37)
w=sys.argv[1:] or ['e','s','m']
if 'e' in w: einzeln()
if 's' in w: schleifen()
if 'm' in w: musik()
for q in w: 
    if q.startswith('musik_'): alt=stueck; stueck=(lambda n,*k,**z: alt(n,*k,**z) if n==q else None); musik(); stueck=alt
