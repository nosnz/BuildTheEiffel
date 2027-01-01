# Aufzug am Kranmast: Fuss mit Zaun und Korb. Meter, offen nach +X
f_=open('D:/BuildTheEiffel/Modelle/fein.py',encoding='utf8').read(); exec(f_[:f_.index('def rohr')])
m=M(); m.box((-.4,0,.03),(4.4,3.6,.06),BETON,.02)
for s in(-1,1): # Zaun seitlich, vorn offen
    for x in(-.9,.1,1.1): m.stab((x,s*1.35,.05),(x,s*1.35,1.25),.035,LACKG,8); m.ball((x,s*1.35,1.27),.05,LACKG,sub=1)
    for z in(.45,.85,1.2): m.stab((-.9,s*1.35,z),(1.1,s*1.35,z),.022,LACKG,6)
    m.box((1.12,s*1.35,.7),(.05,.09,1.3),WARN,.01); [m.box((1.15,s*1.35,.25+i*.3),(.012,.095,.14),GUMMI,0) for i in range(4)]
m.stab((1.1,1.35,1.2),(1.1,1.35,2.5),.045,EISEN,10); m.box((1.12,1.35,2.25),(.05,.95,.6),LACKB,.02); m.box((1.15,1.35,2.25),(.012,.85,.5),hx('F2EBDD'),0); m.box((1.163,1.35,2.25),(.018,.056,.36),LACKR,0); m.box((1.164,1.27,2.36),(.018,.2263,.056),LACKR,0,(pi/4,0,0)); m.box((1.164,1.43,2.36),(.018,.2263,.056),LACKR,0,(-pi/4,0,0)); m.ball((1.1,1.35,2.56),.08,LICHT,mat=1,sub=2)
m.box((.95,-1.35,1.05),(.2,.16,.34),EISEN,.02); m.ball((1.06,-1.35,1.13),.035,GRN,mat=1,sub=2); m.ball((1.06,-1.35,1.0),.035,LACKR,mat=1,sub=2)
fertig('SM_G_LiftFuss',m)
m=M(); m.box((0,0,.06),(1.7,1.7,.1),EISEN,.01)
for i in range(7): m.box((-.7+i*.233,0,.118),(.03,1.55,.012),EISEN2,0)
for x in(-.8,.8):
    for y in(-.8,.8): m.stab((x,y,.1),(x,y,2.45),.045,LACKG,8)
for y in(-.8,.8):
    for z in(.35,1.05,2.4): m.stab((-.8,y,z),(.8,y,z),.028,LACKG,8)
    for i in range(1,9): m.stab((-.8+i*.178,y,.12),(-.8+i*.178,y,1.05),.010,EISEN2,5)
    m.stab((-.8,y,1.05),(.8,y,2.4),.018,LACKG,6)
for z in(.35,1.05,2.4): m.stab((-.8,-.8,z),(-.8,.8,z),.028,LACKG,8)
m.stab((.8,-.8,2.4),(.8,.8,2.4),.028,LACKG,8)
m.box((0,0,2.5),(1.8,1.8,.08),LACKB,.02); m.box((0,0,2.62),(.6,.5,.2),EISEN,.03); m.ball((.7,.7,2.62),.09,LICHT,mat=1,sub=2); m.box((0,0,2.44),(.5,.2,.04),LICHT,.01,mat=1) if False else m.ball((0,0,2.42),.07,LICHT,mat=1,sub=2)
for y in(-.45,.45): # Rollen am Mast
    for z in(.5,2.1): m.box((-.69,y,z),(.14,.16,.19),EISEN,.02); m.zyl((-.76,y,z),.09,.08,GUMMI,'Y',seg=18)
m.box((.35,-.72,1.25),(.34,.1,.42),LACKR,.02); [m.zyl((.35,-.66,1.38-i*.11),.032,.03,(GRN,LICHT,LACKR)[i],'Y',seg=12,bev=0) for i in range(3)]
for y in(-.8,.8): m.box((.86,y,1.2),(.03,.11,2.2),WARN,0); [m.box((.88,y,.3+i*.4),(.012,.115,.18),GUMMI,0) for i in range(5)]
m.box((-.51,0,1.96),(.27,.40,.34),LACKT,.04)
m.zyl((-.63,0,1.96),.10,.32,EISEN,'Y',seg=20)
fertig('SM_G_LiftKorb',m)
# Separate visible pinion, radius 0.14 m; it rolls up the stationary 0.20 m rack.
m=M(); m.zyl((0,0,0),.107,.12,EISEN,'Y',seg=24); m.zyl((0,0,0),.045,.18,STAHL,'Y',seg=16)
for i in range(4):
    a=i*pi/2; m.box((.119*cos(a),0,.119*sin(a)),(.042,.12,.065),STAHL,.004,(0,-a,0))
fertig('SM_G_LiftRitzel',m); q0=open('D:/BuildTheEiffel/Modelle/modelle.py',encoding='utf8').read(); i=q0.index('# ---------------------------------------------------------------- Ausgabe'); j=q0.index("print('FARBE'"); exec(q0[i:j]); print('GERAETE',{o.name:sum(len(p.vertices)-2 for p in o.data.polygons) for o in L})
k=q0.index('# Uebersicht'); e=q0.index("blatt('blatt_maschinen.png'"); exec(q0[k:e]); s.show_shadows=False; sc.view_settings.exposure=1; N={o.name:o for o in L}
for o in sc.objects:
    if o.type=='MESH': o.hide_render=True; o.location=(0,0,0); o.rotation_euler=(0,0,0)
def cp(n,p,r=(0,0,0),f=1): o=bpy.data.objects.new('k',N['SM_'+n].data); sc.collection.objects.link(o); o.location=p; o.rotation_euler=r; o.scale=(f,f,f); return o
sc.render.resolution_x,sc.render.resolution_y=1500,900
def ansicht(datei,T,d):
    K=[cp(*t) for t in T]; bpy.context.view_layer.update(); P=[o.matrix_world@Vector(c) for o in K for c in o.bound_box]; mi=(Vector([min(p[i] for p in P) for i in range(3)])+Vector([max(p[i] for p in P) for i in range(3)]))/2; g=max((a-mi).length for a in P)*2
    d=Vector(d).normalized(); cam.location=mi+d*80; cam.data.clip_end=300; cam.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler(); cam.data.ortho_scale=g; sc.render.filepath='D:/BuildTheEiffel/Modelle/'+datei; bpy.ops.render.render(write_still=True); [bpy.data.objects.remove(o) for o in K]
ansicht('blatt_lift.png',[('G_LiftFuss',(0,0,0)),('G_LiftKorb',(0,0,0)),('G_LiftKorb',(0,4,0))],(1,-.7,.45))
print('FERTIG lift')
