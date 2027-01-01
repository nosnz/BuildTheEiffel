# Authored raw-material stockpiles: deterministic irregular aggregate, scaled in-game
# against actual logical stock/fill ratio. Each has a sealed mound and embedded fragments.
ROOT='D:/BuildTheEiffel/'
q=open(ROOT+'Modelle/modelle.py',encoding='utf8').read();exec(q[:q.index('# ---------------------------------------------------------------- Block')])
from math import sin,cos,pi,sqrt
import random
def pile(n,seed,palette):
    R=random.Random(seed);m=M();b=bmesh.new();N=36; rows=[]
    # 3.4 x 3.3 metre footprint, 1.35 m full-height. Non-symmetric broad crest.
    def edge(a):return 1+.08*sin(3*a+.4)+.065*cos(5*a+1.6)+.035*sin(9*a)
    def height(r,a):return (1-r**1.25)*1.30 + (.09*sin(4*a+r*8)+.065*cos(7*a-r*4))*r*(1-r)
    for k in range(6):
        r=1-k*.185
        row=[]
        for i in range(N):
            a=2*pi*i/N;er=edge(a)*r;z=max(.025,height(r,a))
            row.append(b.verts.new((cos(a)*er*1.63,sin(a)*er*1.58,z)))
        rows.append(row)
    cap=b.verts.new((.13,-.09,1.30))
    for k in range(len(rows)-1):
        for i in range(N):
            j=(i+1)%N
            if (i+k)%2:b.faces.new((rows[k][i],rows[k][j],rows[k+1][i]));b.faces.new((rows[k][j],rows[k+1][j],rows[k+1][i]))
            else:b.faces.new((rows[k][i],rows[k][j],rows[k+1][j]));b.faces.new((rows[k][i],rows[k+1][j],rows[k+1][i]))
    for i in range(N):b.faces.new((rows[-1][i],rows[-1][(i+1)%N],cap))
    b.faces.new(rows[0][::-1]);bmesh.ops.recalc_face_normals(b,faces=b.faces[:]);assert all(e.is_manifold for e in b.edges)
    def col(p):
        t=.5+.5*sin(p.x*19+p.y*23+p.z*7)
        a=palette[0];c=palette[1];return tuple(a[i]*(1-t)+c[i]*t for i in range(3))+(1,)
    m.add(b,col,0,None,20)
    # Partly embedded angular stones, larger below and tighter near crown; no floating or animated decoration.
    for i in range(128):
        a=R.random()*2*pi;r=.10+.82*sqrt(R.random());er=edge(a)*r
        x=cos(a)*er*1.63;y=sin(a)*er*1.58;z=height(r,a)
        sz=R.uniform(.085,.20)*(1+.22*r)
        c=palette[R.randrange(len(palette))]
        m.ball((x,y,z-sz*.22),sz,c,(R.uniform(.72,1.29),R.uniform(.68,1.21),R.uniform(.55,.95)),2,rot=(R.random()*pi,R.random()*pi,R.random()*pi),form=lambda p:1+.16*sin(p.x*8+p.y*6+p.z*4))
    fertig(n,m)
pile('SM_Art_RohErz',915,[hx('704537'),hx('96634A'),hx('A57451'),hx('53372C'),hx('885740')])
pile('SM_Art_RohKohle',467,[hx('393B40'),hx('25282D'),hx('51535A'),hx('1E2126'),hx('42434A')])
for o in L:
    bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
    bpy.ops.export_scene.fbx(filepath=OUT+o.name+'.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',bake_anim=False,colors_type='SRGB')
    print('KZ_RAW_STOCK_EXPORT',o.name,len(o.data.vertices),len(o.data.polygons),flush=True)