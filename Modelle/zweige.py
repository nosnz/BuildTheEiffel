# Aus einzelnen Blaettern (CC0, ambientCG) vier Zweigbilder legen: 0 und 1 Buche, 2 Platane, 3 Buche dicht
import numpy as np,subprocess,sys
sys.path.insert(0,'D:/BuildTheEiffel/Modelle'); from packen import lies,raus
B='D:/BuildTheEiffel/Modelle/netz/blatt/'; r=np.random.default_rng(7); N=1024
def satz(n,nx,ny):
    c=lies(B+n+'_c.jpg',2048); a=lies(B+n+'_a.jpg',2048)[...,0]; o=[]; h,w=2048//ny,2048//nx
    for j in range(ny):
        for i in range(nx):
            A=a[j*h:(j+1)*h,i*w:(i+1)*w]; y,x=np.where(A>.5)
            if len(y)<2000: continue
            q=(slice(y.min(),y.max()+1),slice(x.min(),x.max()+1)); o.append((c[j*h:(j+1)*h,i*w:(i+1)*w][q],A[q]))
    print(n,len(o),[b.shape for _,b in o]); return o
def lege(C,A,bl,x,y,g,l,br,hell): # Blattstiel bei x,y, Richtung g, Laenge l
    c,a=bl; h,w=a.shape; R=int(l*1.2); x0,x1,y0,y1=max(0,int(x-R)),min(N,int(x+R)),max(0,int(y-R)),min(N,int(y+R))
    if x1<=x0 or y1<=y0: return
    X,Y=np.meshgrid(np.arange(x0,x1)-x,np.arange(y0,y1)-y); d=np.array([np.cos(g),np.sin(g)]); u=X*d[0]+Y*d[1]; v=-X*d[1]+Y*d[0]; b=l*w/h*br; sy=(1-u/l)*(h-1); sx=(v/b+.5)*(w-1); m=(sy>=0)&(sy<h-1)&(sx>=0)&(sx<w-1); iy,ix=np.where(m,sy,0).astype(int),np.where(m,sx,0).astype(int); al=np.where(m,a[iy,ix],0); co=c[iy,ix]
    S=np.roll(al,(7,5),(0,1))[...,None]; q=(slice(y0,y1),slice(x0,x1)); C[q]*=1-.45*S; k=(al>.5)[...,None]; C[q]=np.where(k,co**2.2*hell*(.86+.28*np.clip(v/b+.5,0,1))[...,None],C[q]); A[q]=np.maximum(A[q],al)
def strich(C,A,p,q,d):
    n=int(np.hypot(q[0]-p[0],q[1]-p[1]))+1; yy,xx=np.mgrid[0:N,0:N]; dx,dy=q[0]-p[0],q[1]-p[1]; t=np.clip(((xx-p[0])*dx+(yy-p[1])*dy)/(dx*dx+dy*dy),0,1); e=np.hypot(p[0]+dx*t-xx,p[1]+dy*t-yy); m=e<d*(1-.5*t); C[m]=(.10,.07,.04); A[m]=1
def zweig(bl,zahl,gr):
    C=np.zeros((N,N,3)); A=np.zeros((N,N)); st=[]; F=(N/2,N-30); K=(N/2+r.uniform(-40,40),150); strich(C,A,F,K,9)
    for i in range(9):
        t=.12+i*.1; p=(F[0]+(K[0]-F[0])*t,F[1]+(K[1]-F[1])*t); s=1 if i%2 else -1; l=(330*(1-abs(t-.42)*1.05))*r.uniform(.85,1.1); g=-np.pi/2+s*r.uniform(.75,1.15); q=(p[0]+np.cos(g)*l,p[1]+np.sin(g)*l); strich(C,A,p,q,5); st.append((p,q,g))
    st.append((F,K,-np.pi/2)); L=[]
    for k in range(zahl):
        p,q,g=st[r.integers(len(st))] ; t=r.uniform(.25,1.02) if p is not F else r.uniform(.5,1.02); s=r.choice((-1,1)); L.append((p[0]+(q[0]-p[0])*t,p[1]+(q[1]-p[1])*t,g+s*r.uniform(.25,1.25)))
    for i,(x,y,g) in enumerate(L):
        l=gr*r.uniform(.75,1.15); e=(x+np.cos(g)*l,y+np.sin(g)*l)
        if not(24<e[0]<N-24 and 24<e[1]<N-24): continue
        lege(C,A,bl[r.integers(len(bl))],x,y,g,l,r.uniform(.55,1.),(.55+.6*i/len(L))*r.uniform(.85,1.15))
    return C,A
if __name__=='__main__':
    a,b,c=satz('LeafSet024',3,3),satz('LeafSet014',3,2),satz('LeafSet010',2,2); T=[zweig(a,150,150),zweig(a+b,170,140),zweig(c,95,190),zweig(a,230,130)]; G=np.zeros((2048,2048,4))
    for i,(C,A) in enumerate(T):
        lum=C@np.array([.3,.6,.1]); m=A>.5; rel=C/np.maximum(C[m].mean(0),1e-4); rel=.28*np.minimum(rel,2.5)+.72*(lum/lum[m].mean())[...,None]; f=rel.copy(); f[~m]=1 # Rand mit Mittelfarbe fuellen
        G[i//2*N:(i//2+1)*N,i%2*N:(i%2+1)*N]=np.dstack([np.sqrt(np.clip(f/4,0,1)),A]); print('ZWEIG',i,'gefuellt',round(float(m.mean()),2))
    raus('T_Zweig',G)
