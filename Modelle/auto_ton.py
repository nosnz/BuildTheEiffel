"""Deterministic original dry vehicle cargo and body-impact SFX; no recordings or music."""
from pathlib import Path
import math
import wave
import numpy as np

R = 44100
TAU = 2*np.pi
OUT = Path(__file__).parent / "ton"
rng = np.random.default_rng(20261230)

def band(n, lo, hi):
    f=np.fft.rfftfreq(n,1/R)
    g=(1/(1+(lo/np.maximum(f,1e-8))**6))*(1/(1+(f/hi)**6))
    v=np.fft.irfft(np.fft.rfft(rng.standard_normal(n))*g,n)
    return v/(np.std(v)+1e-8)

def mode(d,fs,amps,decays,attack=.0018):
    t=np.arange(round(R*d))/R
    return np.minimum(t/attack,1)*sum(a*np.sin(TAU*f*t)*np.exp(-k*t) for f,a,k in zip(fs,amps,decays))

def hit(d,lo,hi,decay,attack=.001):
    n=round(d*R); t=np.arange(n)/R
    return band(n,lo,hi)*np.minimum(t/attack,1)*np.exp(-decay*t)

def place(y,x,t,gain=1):
    i=round(t*R); take=min(len(x),len(y)-i)
    if take>0: y[i:i+take]+=gain*x[:take]

def save(name,y,peak,rms):
    y=np.asarray(y,dtype=np.float64); y-=y.mean()
    y[:round(.001*R)]*=np.linspace(0,1,round(.001*R))
    y[-round(.025*R):]*=np.linspace(1,0,round(.025*R))
    y*=min(peak/(np.max(np.abs(y))+1e-9),rms/(np.sqrt(np.mean(y*y))+1e-9))
    assert np.isfinite(y).all() and np.max(np.abs(y))<.96
    assert y[0]==0 and y[-1]==0
    data=np.clip(y*32767,-32767,32767).astype('<i2')
    with wave.open(str(OUT/(name+'.wav')),'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(R); w.writeframes(data.tobytes())
    print(f"{name}: {len(y)/R:.3f}s, peak={max(abs(y)):.3f}, rms={np.sqrt(np.mean(y*y)):.3f}")

def cargo(kind,index):
    # A scrape over a steel tailgate, falling pieces and short unpitched settling.
    ore=(kind=="erz")
    d=.59+(.045 if ore else 0)+rng.uniform(-.035,.035)
    y=np.zeros(round(d*R)); t=np.arange(len(y))/R
    # Short granular bed and transient broad rustle, without artificial reverberation.
    shape=(1-np.exp(-t*70))*np.exp(-t*(7 if ore else 9))*np.minimum(t/.027,1)
    y+=shape*(.15 if ore else .22)*band(len(y),420 if ore else 800,3800 if ore else 5900)
    # First hit against box: heavy iron ore has lower spectrum than friable coal.
    f=rng.uniform(100,145) if ore else rng.uniform(180,240)
    place(y, mode(.21,[f,f*1.74,f*3.23,790],[.83,.38,.17,.08],[20,33,46,72])
          +.28*hit(.21,90,1100,24),.029 if ore else .021, .8 if ore else .52)
    # Non-periodic cascade of small independent fragments.
    count=20 if ore else 32
    times=np.sort(rng.beta(1.05,2.50,count)*.39+.015)
    for i,at in enumerate(times):
        base=rng.uniform(115,440) if ore else rng.uniform(310,920)
        amp=rng.uniform(.065,.25)*(1-at/.65)
        frag=mode(.075,[base,base*1.88,base*4.11],[.65,.24,.13],[85,122,158],.00055)
        frag+=.45*hit(.075,450 if ore else 850,4400 if ore else 7200,95,.0004)
        place(y,frag,at,amp)
    # Small dry sheet steel latch response, not a hollow chime.
    for at in [.052+rng.uniform(0,.015),.13+rng.uniform(0,.04)]:
        place(y,mode(.18,[225,573,1190,2250],[.6,.35,.15,.06],[38,58,86,115]),at,.16)
    save("auto_aus_"+kind+str(index),y,.72 if ore else .63,.135 if ore else .12)

def crash(index):
    d=.56+rng.uniform(-.025,.035)
    y=np.zeros(round(d*R))
    # A compact dull body/tyre impulse, followed by short flex and loose fittings.
    f=rng.uniform(53,76)
    place(y,mode(.28,[f,f*1.79,f*2.83,307],[1.0,.62,.34,.16],[13,21,32,55],.0025)
          +.40*hit(.28,45,470,23,.002),.004,.90)
    place(y,.65*hit(.13,220,2100,49,.0008)+mode(.13,[167,459,910],[.43,.30,.10],[44,64,100],.001),.012,.72)
    for i in range(5):
        at=.035+i*.033+rng.uniform(-.010,.012)
        base=rng.uniform(240,430)
        metal=mode(.145,[base,base*2.14,base*3.71,1800],[.52,.38,.14,.08],[32,60,78,125],.001)
        metal+=.24*hit(.145,750,4500,58)
        place(y,metal,at,(.32-.042*i)*rng.uniform(.8,1.15))
    # A single quiet suspension/trim return, no prolonged metallic explosion.
    place(y,mode(.17,[111,282,658],[.5,.23,.09],[27,44,76]),.155+rng.uniform(-.019,.025),.20)
    save("auto_stoss"+str(index),y,.78,.145)

for i in range(3):
    cargo("erz",i)
    cargo("kohle",i)
    crash(i)
