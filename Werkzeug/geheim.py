# geheim.py [Ordner...] : sucht die Werte aus Content/Online/online.txt in allen Dateien, die auf GitHub kaemen, und in den Ordnern. Zeigt nie Werte an.
import os,re,subprocess,sys
B='D:/BuildTheEiffel/'; V=[]
for l in open(B+'Content/Online/online.txt',encoding='utf-8-sig'):
    l=l.strip()
    if l: V.append((l.split('=')[0] if '=' in l else 'Zeile %d'%(len(V)+1), re.split(r'[=:\s]+',l,maxsplit=1)[-1].strip()))
V=[v for v in V if len(v[1])>=8]; assert V; print(len(V),'Werte')
fs=[B+f for f in subprocess.run(['git','-c','core.quotepath=off','ls-files','-co','--exclude-standard','-z'],cwd=B,capture_output=True).stdout.decode().split('\0') if f]
for o in sys.argv[1:]: fs+=[os.path.join(r,x) for r,_,n in os.walk(o) for x in n]
t=0; n=0
for f in fs:
    if not os.path.isfile(f): continue
    d=open(f,'rb').read(); n+=1; t+=len(d)
    if len(d)>50e6: print('GROSS',len(d)//10**6,'MB',f)
    for i,(k,v) in enumerate(V):
        if v.encode() in d or v.encode('utf-16-le') in d: print('TREFFER Wert',i+1,f)
    if b'Content/Online/online.txt' in d and not f.endswith(('.py','.txt','.md','.cpp')): print('VERWEIS',f)
print(n,'Dateien',t//10**6,'MB')
