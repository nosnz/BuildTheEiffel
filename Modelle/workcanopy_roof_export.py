# Targeted export: revised work canopy only; no other output changes.
# Run with Blender in background *after* the game closes.
# Usage: blender -b --python-exit-code 1 -P <script> -- <art_figuren.py> <output-dir>
from pathlib import Path
ROOT='D:/BuildTheEiffel/'
import sys
args=sys.argv[sys.argv.index('--')+1:]
assert len(args)==2
src,out=Path(args[0]),Path(args[1])
assert src.is_file()
out.mkdir(parents=True,exist_ok=True)
q=open(ROOT+'Modelle/modelle.py',encoding='utf8').read(); exec(q[:q.index('# ---------------------------------------------------------------- Block')])
# Override the generic export path: isolated output only.
OUT=str(out).replace('\\','/')+'/'
s=src.read_text(encoding='utf-8-sig')
a=s.index("CREME=hx('E5D4AF')"); b=s.index('m=M();',a);exec(s[a:b])
a=s.index('m=M();\nfor x in(-4.2,0,4.2):');b=s.index('# Export only newly named assets.',a)
sec=s[a:b];assert 'if x==0 and y>0: continue' in sec and '(-s*.20,0,0)' in sec
exec(sec)
assert len(L)==1 and L[0].name=='SM_Art_WorkCanopy'
o=L[0]
vs=[v.co for v in o.data.vertices]
missing=(0,2.7)
posts={ (x,y):sum(abs(v.x-x)<.22 and abs(v.y-y)<.22 and .10<v.z<3.15 for v in vs) for x in (-4.2,0,4.2) for y in (-2.7,2.7)}
assert posts[missing]==0 and all(n>0 for p,n in posts.items() if p!=missing),posts
# Sample RED ROOF vertices via per-face color. At eaves they must be lower
# than near center; top-edge silhouette must be a true / rather than a V.
red=[]
for poly in o.data.polygons:
    if poly.material_index!=0:continue
    for i in poly.vertices:
        v=vs[i]
        # roof panels' long-side extrema distinguish them from all rafters,
        # support posts and fascia (and the narrow ridge cap).
        if 4.52<abs(v.x)<4.59 and v.z>3.32:red.append(tuple(v))
for sign in (-1,1):
    outer=[z for x,y,z in red if 2.85<sign*y<3.00]
    inner=[z for x,y,z in red if -.12<sign*y<.12]
    assert outer and inner,(sign,len(outer),len(inner))
    assert min(inner)>max(outer)+.35,(sign,min(inner),max(outer))
# Sign lettering must extend beyond the front fascia, not to the rear/side.
assert sum(abs(v.x)<2.35 and v.y>2.91 and 3.25<v.z<3.62 for v in vs)>10
bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
bpy.ops.export_scene.fbx(filepath=OUT+o.name+'.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',bake_anim=False,colors_type='SRGB')
print('KZ_WORKCANOPY_ROOF_NATIVE_OK',posts,len(vs),len(o.data.polygons),flush=True)
