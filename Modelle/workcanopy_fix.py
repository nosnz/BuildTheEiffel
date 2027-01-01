# Isolated export of the revised WorkCanopy: one front-centre pillar removed.
# Reuses the exact authored component definitions; exports no other model.
ROOT='D:/BuildTheEiffel/'
q=open(ROOT+'Modelle/modelle.py',encoding='utf8').read(); exec(q[:q.index('# ---------------------------------------------------------------- Block')])
s=open(ROOT+'Modelle/art_figuren.py',encoding='utf-8-sig').read()
a=s.index("CREME=hx('E5D4AF')"); b=s.index('m=M();',a);exec(s[a:b])
a=s.index('m=M();\nfor x in(-4.2,0,4.2):');b=s.index('# Export only newly named assets.',a)
sec=s[a:b]; assert 'if x==0 and y>0: continue' in sec
exec(sec)
assert len(L)==1 and L[0].name=='SM_Art_WorkCanopy'
o=L[0]
bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o

# Local authored vertices are metres; FBX exporter handles unit conversion.
vs=[v.co for v in o.data.vertices]
assert not any(abs(v.x)<.22 and abs(v.y-2.7)<.22 and .10<v.z<3.15 for v in vs),'front centre pillar unexpectedly survives'
for x,y in [(-4.2,-2.7),(4.2,-2.7),(-4.2,2.7),(0,-2.7),(4.2,2.7)]:
    assert any(abs(v.x-x)<.22 and abs(v.y-y)<.22 and .10<v.z<3.15 for v in vs),('missing remaining support',x,y)
bpy.ops.export_scene.fbx(filepath=OUT+o.name+'.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='X',axis_up='Z',bake_anim=False,colors_type='SRGB')
print('KZ_WORKCANOPY_OPEN_FRONT_OK',o.name,len(o.data.vertices),len(o.data.polygons),flush=True)
