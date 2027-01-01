"""Original isolated crane-axis SFX: trolley, wire rope hoist and slew ring."""
from pathlib import Path
import numpy as np
import wave
R=44100; D=8.; N=int(R*D); T=np.arange(N)/R; TAU=2*np.pi
OUT=Path(__file__).parent/'ton'; rng=np.random.default_rng(20261229)
def noise(n,lo,hi):
    z=rng.standard_normal(n); f=np.fft.rfftfreq(n,1/R)
    g=1/(1+(lo/np.maximum(f,1e-8))**8)/(1+(f/hi)**8)
    z=np.fft.irfft(np.fft.rfft(z)*g,n)
    return z/(np.std(z)+1e-10)
def modes(d,fs,amps,decays):
    t=np.arange(int(d*R))/R; fade=np.minimum(t/.0012,1.)
    return fade*sum(a*np.sin(TAU*f*t)*np.exp(-t*k) for f,a,k in zip(fs,amps,decays))
def place(y,x,t,g=1): np.add.at(y,(int(t*R)+np.arange(len(x)))%len(y),x*g)
def bumps(y,count,fs,amp,decay=55):
    for i in range(count):
        f=np.asarray(fs)*rng.uniform(.86,1.14); t=(i+.35)*D/count+rng.uniform(-.015,.015)
        z=modes(.1,f,[1,.6,.35],[decay,decay*1.35,decay*2])
        place(y,z,t,amp*rng.uniform(.55,1.3))
def save(n,x,loop=False,peak=.68):
    x=np.asarray(x,float); x-=x.mean()
    if not loop:
        l=int(.025*R); x[-l:]*=np.linspace(1.,0.,l); x[:88]*=np.linspace(0,1,88)
    x*=min(peak/(np.max(abs(x))+1e-9),.17/(np.sqrt(np.mean(x*x))+1e-9))
    data=np.clip(x*32767,-32767,32767).astype('<i2')
    with wave.open(str(OUT/(n+'.wav')),'wb') as w: w.setnchannels(1);w.setsampwidth(2);w.setframerate(R);w.writeframes(data.tobytes())
    f=np.fft.rfftfreq(len(x),1/R); sp=abs(np.fft.rfft(x*np.hanning(len(x))))**2; centroid=(f*sp).sum()/sp.sum(); low=sp[f<180].sum()/sp.sum(); seam=abs(x[0]-x[-1]);
    if loop: assert seam<.1 and low<.15,(n,seam,low)
    print(n, f'{len(x)/R:.2f}s peak={np.max(abs(x)):.3f} rms={np.sqrt(np.mean(x*x)):.3f} seam={seam:.4f} centroid={centroid:.0f}Hz low<180={low*100:.2f}%')
# Trolley: broad, dry steel-on-rail sound with wheel ticks and periodic paired flange clacks.
y=.105*noise(N,390,2200)+.039*noise(N,1800,6800)*(1+.22*np.sin(TAU*2.5*T))
bumps(y,64,[710,1460,2660],.22,66); bumps(y,14,[410,1020,2300],.26,47)
for i in range(8):
    p=i+.25; place(y,modes(.14,[580,1240,3010],[.7,.45,.2],[42,65,112]),p,.21);place(y,modes(.1,[820,1850,3600],[.7,.32,.19],[74,90,120]),p+.065,.12)
save('schleife_kran_katze',y,True)
# Hoist: wire strands rasping around the pulley; brighter breathy scrape and small spaced ticks.
y=.095*noise(N,650,4300)*(1+.28*np.sin(TAU*3.25*T))+.033*noise(N,2500,9500)+.030*noise(N,290,730)
# Short metallic cable tension squeals are airy resonances, not constant pitched motor harmonics.
z=noise(N,2100,3300); env=(.5+.5*np.sin(TAU*1.375*T+.2))**5; y+=.035*z*env
bumps(y,30,[1150,2650,4750],.092,115); bumps(y,8,[580,1900,3220],.13,75)
save('schleife_kran_seil',y,True)
# Slewing: slower turntable ring tooth impacts and rolling bearing scrape, no engine drone.
y=.095*noise(N,210,1200)*(1+.42*np.sin(TAU*2*T))+.047*noise(N,1200,3300)*(1+.18*np.sin(TAU*4*T))
bumps(y,32,[350,710,1540],.25,44); bumps(y,8,[490,1310,2410],.17,37)
save('schleife_kran_dreh',y,True)
# Each drive has a different brake/contact sound; none use purchase/UI sounds.
for axis,fs,decay in [('katze',[580,1370,3290],58),('seil',[920,2250,4810],78),('dreh',[310,890,1730],33)]:
    for start in [True,False]:
        d=.45 if axis=='katze' else .58 if axis=='seil' else .64; n=int(d*R); t=np.arange(n)/R; y=np.zeros(n)
        place(y,modes(d,fs,[.7,.43,.22],[decay,decay*1.3,decay*2]),.019,.65)
        place(y,modes(.25,[f*.83 for f in fs],[.5,.4,.18],[decay*.8,decay,decay*1.8]),.13 if start else .22,.48)
        lo,hi={'katze':(420,4200),'seil':(1000,6200),'dreh':(240,1900)}[axis]
        env=(np.sin(np.pi*t/d)**2)*(t/d if start else 1-t/d)
        y+=noise(n,lo,hi)*env*.18
        save('kran_'+axis+('_an' if start else '_aus'),y,False,.58)
