# Fotomaterial (CC0) in Spieltexturen: C = Farbe geteilt durch Mittelwert (Wurzel, /4) + Rauheit, N = Steigung x/y, Verschattung, Hoehe
import numpy as np,subprocess,sys,os
from concurrent.futures import ThreadPoolExecutor
Q='D:/BuildTheEiffel/Modelle/netz/tex/'; Z='D:/BuildTheEiffel/Modelle/texturen/'; G={'Gras':2048,'Kies':2048,'Asphalt':2048,'Pflaster':2048,'Platten':2048,'Erde':1024}
def lies(f,n):
    b=subprocess.run(['ffmpeg','-v','error','-i',f,'-vf',f'scale={n}:{n}:flags=area','-f','rawvideo','-pix_fmt','rgb24','-'],capture_output=True).stdout; return np.frombuffer(b,np.uint8).reshape(n,n,3).astype(np.float32)/255
def raus(n,a): a=(np.clip(a,0,1)*255+.5).astype(np.uint8); subprocess.run(['ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','rgba','-s',f'{a.shape[1]}x{a.shape[0]}','-i','-',Z+n+'.png'],input=a.tobytes(),check=True)
def fern(a,n): # grossflaechige Helligkeitsunterschiede daempfen, sonst sieht man die Kachel
    F=np.fft.fft2(a.mean(2)); f=np.fft.fftfreq(n)*n; q=np.hypot(*np.meshgrid(f,f)); t=np.fft.ifft2(F*np.exp(-(q/3.)**2)).real; return a*(a.mean()/np.maximum(t,1e-3))[...,None]**.75
def tex(k):
    n=G.get(k,1024); c=lies(Q+k+'_c.jpg',n)**2.2; c=fern(c,n); rel=c/c.mean((0,1)); r=lies(Q+k+'_r.jpg',n)[...,:1]; raus('T_'+k+'C',np.dstack([np.sqrt(np.clip(rel/4,0,1)),r]))
    m=lies(Q+k+'_n.jpg',n)*2-1; z=np.maximum(m[...,2:],.25); s=-m[...,:2]/z; o=lies(Q+k+'_o.jpg',n)[...,:1] if os.path.exists(Q+k+'_o.jpg') else np.ones((n,n,1)); h=lies(Q+k+'_h.jpg',n)[...,:1]; h=(h-h.min())/(np.ptp(h)+1e-6); raus('T_'+k+'N',np.dstack([s*.5+.5,o,h])); return k,n,round(float(r.mean()),2),round(float(np.abs(s).mean()),3)
if __name__=='__main__':
    K=sys.argv[1:] or ['Gras','Kies','Asphalt','Pflaster','Platten','Erde','Putz','Ziegel','Holz','Rinde','Metall','Stahl','Beton','Fels','Stoff','Leder']
    with ThreadPoolExecutor(5) as p: [print('TEXTUR',*x) for x in p.map(tex,K)]
    # Himmel: obere Halbkugel als Bild, Sonne gedaempft
    b=subprocess.run(['ffmpeg','-v','error','-i','D:/BuildTheEiffel/Modelle/netz/himmel/kloofendal_48d_partly_cloudy_puresky.hdr','-f','rawvideo','-pix_fmt','gbrpf32le','-'],capture_output=True).stdout; a=np.frombuffer(b,np.float32).reshape(3,2048,4096)[[2,0,1]].transpose(1,2,0); l=a.sum(2); y,x=np.unravel_index(l.argmax(),l.shape); print('SONNE Spalte',x,'von 4096, Hoehe',round(90-y/2048*180,1),'Mittel',a[:1024].mean((0,1)).round(2),'95%',np.percentile(a[:1024],95).round(2))
    a=a[:1024].copy(); a=np.minimum(a,np.percentile(a,99.2)); a=a/a.max(); raus('T_Himmel',np.dstack([np.sqrt(a),np.ones(a.shape[:2])]))
