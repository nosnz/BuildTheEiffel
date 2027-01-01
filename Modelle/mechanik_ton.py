"""Original, isolated machinery SFX. No music or other game assets are touched."""
from pathlib import Path
import numpy as np
import wave
R=44100; TAU=2*np.pi; D=6.; N=int(R*D); T=np.arange(N)/R
OUT=Path(__file__).parent/'ton'; rng=np.random.default_rng(20261228)
def band(n,lo,hi):
    x=rng.standard_normal(n); f=np.fft.rfftfreq(n,1/R)
    response=1/(1+(lo/np.maximum(f,1e-8))**6)/(1+(f/hi)**6)
    x=np.fft.irfft(np.fft.rfft(x)*response,n)
    return x/(np.std(x)+1e-12)
def tone(f,phase=0): return np.sin(TAU*f*T+phase)
def click(d,fs,amps,decays):
    t=np.arange(int(R*d))/R; attack=np.minimum(t/.0018,1.)
    return attack*sum(a*np.sin(TAU*f*t)*np.exp(-t*k) for f,a,k in zip(fs,amps,decays))
def place(y,x,t,g=1):
    loc=(int(t*R)+np.arange(len(x)))%len(y); np.add.at(y,loc,x*g)
def gears(period,amplitude,base):
    y=np.zeros(N); spacing=1/period
    for i in range(round(D*period)):
        f=base*(1+rng.uniform(-.08,.08))
        x=click(.065,[f,f*2.35,f*3.1],[.65,.32,.18],[70,92,125])
        place(y,x,(i+.2)*spacing+rng.uniform(-.0018,.0018),amplitude*rng.uniform(.68,1.15))
    return y
def save(name,y,loop=False,peak=.69):
    y=np.asarray(y,dtype=np.float64); y-=y.mean()
    if not loop:
        n=min(int(.035*R),len(y)//2); y[-n:]*=np.linspace(1,0,n); y[:int(.0015*R)]*=np.linspace(0,1,int(.0015*R))
    y*=min(peak/(np.max(np.abs(y))+1e-9),.19/(np.sqrt(np.mean(y*y))+1e-9))
    if loop:
        # Cyclic FFT noise and commensurate oscillator phases are inherently periodic.
        assert abs(y[0]-y[-1])<.17, (name,y[0],y[-1])
    data=np.clip(y*32767,-32767,32767).astype('<i2')
    with wave.open(str(OUT/(name+'.wav')),'wb') as w: w.setnchannels(1);w.setsampwidth(2);w.setframerate(R);w.writeframes(data.tobytes())
    print(name, f'{len(y)/R:.2f}s peak {np.max(abs(y)):.3f} rms {np.sqrt(np.mean(y*y)):.3f} seam {abs(y[0]-y[-1]):.4f}')
# Hard steel worm drive + loaded hoist: predominantly gear mesh, not combustion/exhaust.
crane=.09*tone(50)+.20*tone(186)+.14*tone(373,.5)+.07*tone(559,1.1)
crane+=.095*tone(724,.55*np.sin(TAU*2.5*T))+.04*tone(1086,.32*np.sin(TAU*3*T))
crane+=.08*band(N,180,1900)*(1+.18*tone(2.5))+.022*band(N,1800,6800)+gears(15,.23,580)+gears(6,.12,830)
save('schleife_kran',crane,True)
# Electric passenger lift: smoother induction hum, gear mesh whir and guide roller friction.
lift=.075*tone(50)+.19*tone(100)+.085*tone(150,.3)+.05*tone(240)+.082*tone(512,.32*np.sin(TAU*1.5*T))
lift+=.06*band(N,150,950)+.045*band(N,700,4600)*(1+.2*tone(2))+gears(8,.078,850)
save('schleife_aufzug',lift,True,.61)
# Smaller ore hoist: cable rubbing the drum, loaded pawl wheels, granular bearing noise.
freight=.07*tone(50)+.12*tone(144)+.095*tone(380,.4)+.04*tone(760)+.072*band(N,130,2100)+.04*band(N,1800,6200)+gears(12,.25,610)+gears(3,.19,340)
save('schleife_fracht',freight,True,.66)
def transition(name,kind,start):
    d=.65 if kind=='kran' else .58; n=int(R*d); t=np.arange(n)/R
    # Contactors release/set followed by mechanical load and a short brake-pad whir.
    metal=click(d,[138,466,1088,1830,3280],[.5,.7,.4,.23,.15],[16,21,39,62,120]); y=metal*.72
    place(y,click(.16,[280,740,1370],[.45,.4,.24],[28,50,73]),.10 if start else .22,.64)
    f0,f1=(115,308) if start else (308,102); ph=TAU*(f0*t+(f1-f0)*t*t/(2*d)); env=np.sin(np.pi*t/d)**2
    y+=env*(.16*np.sin(ph)+.07*np.sin(2.4*ph)+.055*band(n,260,3500))
    if kind=='aufzug': y*=.78
    save(name,y,False,.69)
for kind in ['kran','aufzug','fracht']:
    transition(kind+'_an',kind,True);transition(kind+'_aus',kind,False)
