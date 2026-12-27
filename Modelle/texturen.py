# Kachelbare Texturen, selbst gerechnet. R = Helligkeit, G/B = Steigung (fuer Relief), A = Zufall je Blatt, Stein oder Halm
import numpy as np, zlib, struct, sys, math
N=1024; r=np.random.default_rng(1889); Y,X=np.mgrid[0:N,0:N].astype(np.float32)
f=np.fft.fftfreq(N)*N; FY,FX=np.meshgrid(f,f,indexing='ij'); FR=np.hypot(FX,FY)
def norm(a): return (a-a.mean())/(a.std()+1e-9)
def rausch(lo,hi,p=1.,sx=1,sy=1): F=np.fft.fft2(r.standard_normal((N,N))); q=np.hypot(FX*sx,FY*sy)+1e-6; return norm(np.fft.ifft2(F*np.where((q>=lo)&(q<=hi),q**-p,0)).real)
def weich(a,s): return np.fft.ifft2(np.fft.fft2(a)*np.exp(-2*(math.pi*s*FR/N)**2)).real
def st(x,a,b): t=np.clip((x-a)/(b-a),0,1); return t*t*(3-2*t)
def zellen(k,jit=.9): # Voronoi, Abstand zur Kante, Nummer
    P=r.random((k,k,2))*jit+(1-jit)/2; ID=r.random((k,k)); g=N/k; I,J=(Y//g).astype(int),(X//g).astype(int); u,v=Y/g,X/g; d1=np.full((N,N),9.); d2=d1.copy(); w=np.zeros((N,N))
    for a in range(-2,3):
        for b in range(-2,3):
            i,j=I+a,J+b; p=P[i%k,j%k]; d=np.hypot(u-i-p[...,0],v-j-p[...,1]); n=d<d1; d2=np.where(n,d1,np.minimum(d2,d)); w=np.where(n,ID[i%k,j%k],w); d1=np.where(n,d,d1)
    return d1,d2-d1,w
def stempel(n,gr,form):
    h=np.zeros((N,N),np.float32); id_=np.zeros((N,N),np.float32); li=np.zeros((N,N),np.float32)
    for k in range(n):
        s=gr*(.75+.5*r.random()); c=int(s*1.1)+2; y0,x0,a=r.random()*N,r.random()*N,r.random()*2*math.pi; yy,xx=np.mgrid[-c:c+1,-c:c+1]; u=(xx*math.cos(a)+yy*math.sin(a))/s; v=(-xx*math.sin(a)+yy*math.cos(a))/s
        m,p,l=form(u,v); I=((int(y0)+yy)%N,(int(x0)+xx)%N); z=p+k/n*1.2; o=m&(z>h[I]); h[I]=np.where(o,z,h[I]); id_[I]=np.where(o,r.random(),id_[I]); li[I]=np.where(o,l,li[I])
    return h,id_,li
def raus(name,h,hell,zahl,relief):
    gx=(np.roll(h,-1,1)-np.roll(h,1,1))*relief; gy=(np.roll(h,-1,0)-np.roll(h,1,0))*relief; hell=np.clip(.5+(hell-hell.mean()),0,1)
    B=(np.clip(np.stack([hell,gx*.5+.5,gy*.5+.5,zahl],-1),0,1)*255+.5).astype(np.uint8); z=b''.join(b'\0'+q.tobytes() for q in B)
    ch=lambda t,d: struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d)); open(f'D:/BuildTheEiffel/Modelle/texturen/T_{name}.png','wb').write(b'\x89PNG\r\n\x1a\n'+ch(b'IHDR',struct.pack('>IIBBBBB',N,N,8,6,0,0,0))+ch(b'IDAT',zlib.compress(z,6))+ch(b'IEND',b'')); print('TEXTUR',name,round(float(np.abs(gx).mean()),3))
def halm(u,v): w=.055*(1-np.clip(u,-1,1))*.6+.012; b=v-.10*u*u; return (np.abs(u)<1)&(np.abs(b)<w),(u+1)*.35-np.abs(b)*2,.25+.32*(u+1)-np.abs(b)*2.2
h,i,l=stempel(9000,58,halm); raus('Gras',weich(h,.7),.75*l*(h>0)+.18*np.clip(h,0,1.6),i,2.2)
def blatt(u,v): w=.46*np.sqrt(np.clip(1-u*u,0,1))*(1-.35*u); m=(np.abs(u)<1)&(np.abs(v)<w); return m,.5*(1-(v/(w+1e-3))**2)-.22*np.exp(-(v/.05)**2)+.12*u,.55-.18*np.exp(-(v/.035)**2)+.16*u-.10*np.abs(v)
h,i,l=stempel(1500,54,blatt); raus('Laub',weich(h,1.2),.7*l*(h>0)+.30*np.clip(h,0,1.7),i,3.2)
d,k,i=zellen(46); d2,k2,i2=zellen(90); h=st(k,0,.35)*.8*(i>.35)+st(k2,0,.4)*.4; raus('Kies',weich(h,1.3),.22*h+.22*(i-.5)*(i>.35)+.10*(i2-.5)+.02*rausch(20,200),i,3)
d,k,i=zellen(120); ri=rausch(2,60,1.6); riss=np.exp(-(ri/.018)**2)*st(rausch(1,4),.5,1.2); h=st(k,0,.5)*(.4+.6*i); raus('Asphalt',weich(h,.8)-riss*1.2,.20*(i-.5)+.10*h+.035*rausch(1,8)-.35*weich(riss,.7),i,1.6)
ze=16; g=N/ze; row=(Y//g).astype(int); off=(row%2)*.5; k=8; u=X/(N/k)+off; ID=r.random((ze,k)); co=np.floor(u).astype(int); i=ID[row,co%k]; fu=np.abs(u-co-.5)*(N/k); fv=np.abs(Y/g-row-.5)*g; ra=np.minimum(N/k/2-fu,g/2-fv); ra=ra+2*rausch(4,40); fuge=st(ra,1,6); raus('Platten',fuge*1.0+.05*rausch(10,120),.17*(i-.5)+.30*fuge+.04*rausch(3,90),i,2.2)
ze=32; g=N/ze; row=(Y//g).astype(int); u=X/(N/k)+(row%2)*.5; ID=r.random((ze,k)); co=np.floor(u).astype(int); i=ID[row,co%k]; ra=np.minimum(N/k/2-np.abs(u-co-.5)*(N/k),g/2-np.abs(Y/g-row-.5)*g)+rausch(8,60); fuge=st(ra,1,4); raus('Ziegel',fuge+.06*rausch(20,200),.30*(i-.5)+.28*fuge+.04*rausch(4,90),i,1.8)
b=rausch(3,120,1.1,1,.16)+.35*rausch(20,300,.6,1,.25); ri=np.abs(rausch(3,40,1.2,1,.13)); h=.6*st(ri,0,.9)+.10*b; raus('Rinde',weich(h,1),.42*st(ri,0,.8)+.06*b,np.clip(.5+.2*rausch(1,8),0,1),6)
y=Y/N*18+.35*rausch(1,6,1.4,1,1)+.0; h=.5+.5*np.sin(y*2*math.pi); fa=rausch(8,400,.4,.05,1); raus('Holz',.5*weich(h,1)+.10*fa,.16*(h-.5)+.055*fa+.03*rausch(1,6),h,1.8)
kr=np.exp(-(rausch(2,40,1.4)/.012)**2)*st(rausch(2,9),.3,1.1); ab=st(rausch(3,90,1.2),1.35,1.6); h=.08*rausch(30,400,.3)-.5*ab-.3*kr; raus('Lack',weich(h,.8),.030*rausch(1,10)+.022*rausch(60,400,.2)+.13*kr-.16*ab,ab,1.6)
gr=rausch(3,300,1.0); po=st(rausch(20,160,.6),1.7,2.3); raus('Putz',.12*gr-.5*weich(po,1),.045*gr+.04*rausch(1,8)-.16*po,np.clip(.5+.2*gr,0,1),2.6)
w=rausch(3,40,1.7)+.35*np.abs(rausch(4,24,1.3)); raus('Wasser',w,.12*norm(w),np.clip(.5+.2*w,0,1),6)
