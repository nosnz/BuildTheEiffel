# Fuegt mehrere Bilder zu einem Uebersichtsblatt zusammen: blender -b -P blatt.py -- ziel.png spalten breite bild...
import bpy,sys,numpy as np
a=sys.argv[sys.argv.index('--')+1:]; z,sp,w=a[0],int(a[1]),int(a[2]); T=[]
for f in a[3:]:
    i=bpy.data.images.load(f); i.scale(w,int(w*i.size[1]/i.size[0])); T.append(np.array(i.pixels[:]).reshape(i.size[1],i.size[0],4)[::-1])
h=max(t.shape[0] for t in T); ze=(len(T)+sp-1)//sp; B=np.ones((ze*h,sp*w,4))
for k,t in enumerate(T): B[(k//sp)*h:(k//sp)*h+t.shape[0],(k%sp)*w:(k%sp)*w+w]=t
o=bpy.data.images.new('b',sp*w,ze*h); o.pixels=B[::-1].ravel().tolist(); o.filepath_raw=z; o.file_format='PNG'; o.save()
