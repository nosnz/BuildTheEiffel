# Liest die Modelle ein und legt Materialien und Startkarte an
import unreal as u, glob, os
E=u.MaterialEditingLibrary; A=u.AssetToolsHelpers.get_asset_tools(); P=u.MaterialProperty; Z='/Game/KZ'
F1=u.CustomMaterialOutputType.CMOT_FLOAT1; F3=u.CustomMaterialOutputType.CMOT_FLOAT3
def neu(n):
    p=Z+'/'+n
    if u.EditorAssetLibrary.does_asset_exist(p): u.EditorAssetLibrary.delete_asset(p)
    return A.create_asset(n,Z,u.Material,u.MaterialFactoryNew())
def ex(m,c,**k):
    e=E.create_material_expression(m,c)
    for a,b in k.items(): e.set_editor_property(a,b)
    return e
def vec(m,n,c): return ex(m,u.MaterialExpressionVectorParameter,parameter_name=n,default_value=u.LinearColor(*c))
def sca(m,n,v): return ex(m,u.MaterialExpressionScalarParameter,parameter_name=n,default_value=v)
def pid(m,i,v): return ex(m,u.MaterialExpressionPerInstanceCustomData,data_index=i,const_default_value=v)
def hlsl(m,code,typ,ins):
    l=[]
    for n,_ in ins: i=u.CustomInput(); i.set_editor_property('input_name',n); l.append(i)
    c=ex(m,u.MaterialExpressionCustom,code=code,output_type=typ,inputs=l)
    for n,s in ins: E.connect_material_expressions(s,'',c,n)
    return c
def zu(e,p): E.connect_material_property(e,'',p)
def fertig(m): E.recompile_material(m); u.EditorAssetLibrary.save_loaded_asset(m); u.log('KZMATERIAL '+m.get_name())
def konst(m,v): return ex(m,u.MaterialExpressionConstant,r=v)
# Farbe = Eckenfarbe * Toenung je Instanz; Raster zeigt die 10x10 Bloecke, aus denen ein Block besteht
FARBE='''float3 c=pow(max(V.rgb,0),2.2)*float3(R,G,B);
if(Q>0){float2 a=U*10;float2 w=fwidth(a);float2 f=abs(frac(a)-.5);float2 l=smoothstep(.5-.05-w,.5-.05+w,f);float k=saturate(1.3-max(w.x,w.y)*1.6)*Q;
float h=frac(sin(dot(floor(a),float2(12.9898,78.233)))*43758.5);c*=lerp(1,(.86+.24*h)*(1-.5*max(l.x,l.y)),k);}
return c;'''
def grund(m):
    m.set_editor_property('used_with_instanced_static_meshes',True)
    ins=[('V',ex(m,u.MaterialExpressionVertexColor)),('R',pid(m,0,1)),('G',pid(m,1,1)),('B',pid(m,2,1)),('Q',pid(m,3,0)),('U',ex(m,u.MaterialExpressionTextureCoordinate))]
    return hlsl(m,FARBE,F3,ins)
# ---- Texturen: R Helligkeit, G/B Steigung, A Zufall
for datei in sorted(glob.glob('D:/BuildTheEiffel/Modelle/texturen/*.png')):
    n=os.path.basename(datei)[:-4]; ziel='D:/BuildTheEiffel/Content/KZ/Texturen/'+n+'.uasset'
    if os.path.exists(ziel) and os.path.getmtime(ziel)>os.path.getmtime(datei): continue
    t=u.AssetImportTask()
    for a,b in dict(filename=datei,destination_path=Z+'/Texturen',destination_name=n,automated=True,replace_existing=True,save=False).items(): t.set_editor_property(a,b)
    A.import_asset_tasks([t]); x=u.load_asset(Z+'/Texturen/'+n)
    x.set_editor_property('srgb',False); x.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP); x.set_editor_property('mip_gen_settings',u.TextureMipGenSettings.TMGS_FROM_TEXTURE_GROUP); u.EditorAssetLibrary.save_loaded_asset(x,False); u.log('KZTEXTUR '+n)
DREI="""float3 n=normalize(NL);float3 w=pow(abs(n),5);w/=w.x+w.y+w.z;float3 p=L*.01;float4 t=0;float3 g=0;float4 a_,b_,c_;
#define LIES(T,s,k,m) {a_=T.Sample(T##Sampler,float2(p.y,-p.z)/(s));b_=T.Sample(T##Sampler,float2(p.x,-p.z)/(s));c_=T.Sample(T##Sampler,p.xy/(s));t+=(m)*(a_*w.x+b_*w.y+c_*w.z);a_=a_*2-1;b_=b_*2-1;c_=c_*2-1;g+=(m)*(k)*(w.x*float3(0,a_.g,-a_.b)+w.y*float3(b_.g,0,-b_.b)+w.z*float3(c_.g,c_.b,0));}
"""
def tex(m,n): return ex(m,u.MaterialExpressionTextureObject,texture=u.load_asset(Z+'/Texturen/T_'+n),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
def relief(m,code,texe,ins,welt=False,zusatz=()):
    """code setzt c (Farbe), ro (Rauheit) und g (Steigung)"""
    m.set_editor_property('used_with_instanced_static_meshes',True); m.set_editor_property('tangent_space_normal',False)
    nw=ex(m,u.MaterialExpressionVertexNormalWS)
    if welt: L=ex(m,u.MaterialExpressionWorldPosition); NL=nw
    else:
        L=ex(m,u.MaterialExpressionLocalPosition); NL=ex(m,u.MaterialExpressionTransform,transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD,transform_type=u.MaterialVectorCoordTransform.TRANSFORM_INSTANCE); E.connect_material_expressions(nw,'',NL,'')
    alle=[('L',L),('NL',NL)]+ins+[(t,tex(m,t)) for t in texe]
    l=[]
    for n,_ in alle: i=u.CustomInput(); i.set_editor_property('input_name',n); l.append(i)
    o=[]
    for n,ty in [('Ro',F1),('Gr',F3)]+[(z_,F1) for z_ in zusatz]: q=u.CustomOutput(); q.set_editor_property('output_name',n); q.set_editor_property('output_type',ty); o.append(q)
    k=ex(m,u.MaterialExpressionCustom,code=DREI+'float ro=.7;float3 c=1;'+code+'\nRo=ro;Gr=g;return c;',output_type=F3,inputs=l,additional_outputs=o)
    for n,x in alle: E.connect_material_expressions(x,'',k,n)
    if welt: gw=k; gn='Gr'
    else: gw=ex(m,u.MaterialExpressionTransform,transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_INSTANCE,transform_type=u.MaterialVectorCoordTransform.TRANSFORM_WORLD); E.connect_material_expressions(k,'Gr',gw,''); gn=''
    h=u.MaterialExpressionCustom; ein=[('N',nw,''),('G',gw,gn),('O',k,'Gr')]; l=[]
    for n,_,_ in ein: i=u.CustomInput(); i.set_editor_property('input_name',n); l.append(i)
    z=ex(m,h,code='float3 d=G/max(1e-5,length(G))*min(1.6,length(O));return normalize(N-(d-N*dot(d,N)));',output_type=F3,inputs=l)
    for n,x,a in ein: E.connect_material_expressions(x,a,z,n)
    E.connect_material_property(k,'',P.MP_BASE_COLOR) if False else None
    E.connect_material_property(z,'',P.MP_NORMAL); E.connect_material_property(k,'Ro',P.MP_ROUGHNESS); return k
def farbe(m): return [('V',ex(m,u.MaterialExpressionVertexColor)),('R',pid(m,0,1)),('G',pid(m,1,1)),('B',pid(m,2,1))]
def anfarbe(m,k): E.connect_material_property(k,'return',P.MP_BASE_COLOR) or E.connect_material_property(k,'',P.MP_BASE_COLOR)
FA='c=pow(max(V.rgb,0),2.2)*float3(R,G,B);'
# Baeume und Buesche: Blaetter oder Rinde, je nach Grundfarbe
WIND="""float3 q=WP*.01;float h=saturate((q.z-O.z*.01-1.)/6.);float a=T*1.1+O.x*.0013+O.y*.0017;float3 d=float3(sin(a)+.5*sin(a*2.3+1),cos(a*.8)+.4*sin(a*1.9),0)*4.5*h;"""
def wind(m,rest):
    zu(hlsl(m,WIND+rest,F3,[('WP',ex(m,u.MaterialExpressionWorldPosition,world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)),('O',ex(m,u.MaterialExpressionObjectPositionWS)),('T',ex(m,u.MaterialExpressionTime)),('V',ex(m,u.MaterialExpressionVertexColor))]),P.MP_WORLD_POSITION_OFFSET)
SO='float3 so=float3(.59,.31,.74);' # Richtung zur Sonne
m=neu('M_Natur')
k=relief(m,FA+"""float blatt=max(step(V.r,V.g+.004),step(V.g+.012,V.b));Du=0;
if(blatt>.5){LIES(Laub,1.7,1.35,1.)float3 lo=c;c*=.40+1.2*t.r;c*=lerp(float3(.84,.95,.78),float3(1.2,1.08,.90),t.a);c+=lo*.6*pow(saturate(t.r-.5),1.4);c*=.74+.40*saturate(NW.z*.5+.5);
"""+SO+"""Du=pow(saturate(dot(normalize(WP-K),so)),3.)*.35;ro=.76;}
else{LIES(Rinde,1.1,1.0,1.)c*=.40+1.2*t.r;ro=.9;}""",['Laub','Rinde'],farbe(m)+[('K',ex(m,u.MaterialExpressionCameraPositionWS)),('WP',ex(m,u.MaterialExpressionWorldPosition)),('NW',ex(m,u.MaterialExpressionVertexNormalWS))],zusatz=['Du']); anfarbe(m,k); zu(konst(m,.2),P.MP_SPECULAR)
gl=ex(m,u.MaterialExpressionMultiply); E.connect_material_expressions(k,'return',gl,'A') or E.connect_material_expressions(k,'',gl,'A'); E.connect_material_expressions(k,'Du',gl,'B'); zu(gl,P.MP_EMISSIVE_COLOR); wind(m,'return d;'); fertig(m)
# Einzelne Blaetter: beidseitig, weich beleuchtet, Sonne scheint durch
m=neu('M_Laub'); m.set_editor_property('two_sided',True); m.set_editor_property('used_with_instanced_static_meshes',True); m.set_editor_property('tangent_space_normal',False)
fi=farbe(m); wp=ex(m,u.MaterialExpressionWorldPosition); ob=ex(m,u.MaterialExpressionObjectPositionWS); ka=ex(m,u.MaterialExpressionCameraPositionWS)
bf=hlsl(m,'return pow(max(V.rgb,0),2.2)*float3(R,G,B);',F3,fi); zu(bf,P.MP_BASE_COLOR); zu(konst(m,.7),P.MP_ROUGHNESS); zu(konst(m,.2),P.MP_SPECULAR)
zu(hlsl(m,'float3 d=(WP-O)*.01;return normalize(float3(d.xy/max(length(d.xy),.2)*.75,.75));',F3,[('WP',wp),('O',ob)]),P.MP_NORMAL)
zu(hlsl(m,SO+'return C*(.05+.9*pow(saturate(dot(normalize(WP-K),so)),3.));',F3,[('C',bf),('WP',wp),('K',ka)]),P.MP_EMISSIVE_COLOR); wind(m,'float b=T*3.1+dot(q,float3(5.7,4.3,3.1));return d+float3(sin(b),cos(b*1.3),sin(b*.7))*1.7;'); fertig(m)
# Maschinen, Werkzeuge, Bauwerke: Holz, Stein oder Lack mit Gebrauchsspuren
DING="""float3 v=V.rgb;float su=max(v.r,max(v.g,v.b))-min(v.r,min(v.g,v.b));float holz=step(.2,v.r-v.b)*step(.52,v.g/max(v.r,.01))*step(v.g/max(v.r,.01),.74)*step(v.r,.86);float stein=step(su,.24)*step(.6,v.g)*step(v.b,v.r-.02);
if(holz>.5){LIES(Holz,.9,.55,1.)c*=.52+.96*t.r;ro=.78;}else if(stein>.5){LIES(Putz,1.6,.8,1.)c*=.45+1.1*t.r;ro=.88;}
else{LIES(Lack,1.5,.6,1.)c*=.30+1.4*t.r;c=lerp(c,float3(.30,.17,.10)*(.6+.8*t.r),t.a*.35*step(.2,su));ro=lerp(.42,.75,t.a)+(.5-t.r)*.5;}"""
for n,welt in(('M_Ding',False),('M_Eisen',True)):
    m=neu(n); fi=farbe(m)
    if welt: k=relief(m,FA+"LIES(Lack,1.8,.7,1.)c*=.20+1.6*t.r;c=lerp(c,c*float3(1.25,.72,.5),t.a*.6);ro=lerp(.5,.8,t.a);",['Lack'],fi,True)
    else: k=relief(m,FA+DING,['Holz','Putz','Lack'],fi)
    anfarbe(m,k); zu(konst(m,.4),P.MP_SPECULAR); gl=hlsl(m,'return pow(max(V.rgb,0),2.2)*float3(R,G,B)*E;',F3,fi+[('E',pid(m,4,0))]); zu(gl,P.MP_EMISSIVE_COLOR); fertig(m)
m=neu('M_Matt'); f=grund(m); zu(f,P.MP_BASE_COLOR); zu(konst(m,.52),P.MP_ROUGHNESS); zu(konst(m,.35),P.MP_SPECULAR)
zu(hlsl(m,'return C*E;',F3,[('C',f),('E',pid(m,4,0))]),P.MP_EMISSIVE_COLOR); fertig(m)
m=neu('M_Leucht'); f=grund(m); zu(hlsl(m,'return C*.2;',F3,[('C',f)]),P.MP_BASE_COLOR); zu(konst(m,.7),P.MP_ROUGHNESS); zu(hlsl(m,'return C*S;',F3,[('C',f),('S',sca(m,'Staerke',1.6))]),P.MP_EMISSIVE_COLOR); fertig(m)
# Hauswand: U = Fensterachsen, V = Hoehe in Metern. V unter null: glatte Flaeche, -20 Dachschraege mit Gauben, -30 Gelaender
HA='''c=pow(max(V.rgb,0),2.2);float u=U.x,v=1-U.y; /* Unreal dreht V beim Einlesen um */float2 fw=fwidth(U)+1e-4;
float b=frac(u)-.5;float mod=step(1.9,S);float h=frac(S*7.31);float3 glas=float3(.045,.062,.085);
#define R(aa,bb) saturate(((bb)-abs(aa))/fw.x+.5)
#define Z(aa,lo,hi) (saturate(((aa)-(lo))/fw.y+.5)*saturate(((hi)-(aa))/fw.y+.5))
if(v>-.5){float eg=step(v,4.2);float f=eg>0?v:(v-4.2)-3.1*floor((v-4.2)/3.1);float st=floor((v-4.2)/3.1);
 float r=frac(sin(dot(float2(floor(u),st),float2(12.99,78.23))+S*91.)*43758.5);
 if(eg>0){float la=step(.32,h)*(1-mod);float3 lf=h<.5?float3(.16,.03,.03):h<.68?float3(.03,.09,.07):h<.85?float3(.04,.06,.12):float3(.05,.04,.035);
  float o=R(b,.43)*Z(v,.35,3.05);float g=R(b,.36)*Z(v,.6,2.85);float s=R(b,.47)*Z(v,3.05,3.65);c*=.93;float q=abs(frac(v/.45)-.5);c*=1-.10*smoothstep(.44,.5,q)*saturate(1.5-fw.y*6);
  float3 w=lerp(c,lf,o*la);w=lerp(w,lf*1.5,s*la);w=lerp(w,lerp(glas,float3(.55,.42,.22),.35*step(.6,r)),g*la);float g2=R(b,.21)*Z(v,.9,3.);w=lerp(w,glas,g2*(1-la));c=w;}
 else if(mod>0){float g=R(b,.44)*Z(f,.75,2.55);c=lerp(c,glas*(1+.8*r),g);}
 else{float ra=R(b,.245)*Z(f,.22,2.62);float g=R(b,.19)*Z(f,.34,2.5);float sp=1-R(b,.018);float q=Z(f,1.72,1.80);float3 fe=lerp(float3(.62,.60,.55),glas*(1+1.1*r),sp*(1-q));
  float la=R(abs(b)-.325,.075)*Z(f,.34,2.5)*step(.38,frac(h*5.3));float3 lc=h<.3?float3(.55,.55,.52):h<.48?float3(.16,.27,.38):h<.66?float3(.12,.27,.19):h<.8?float3(.36,.10,.09):h<.9?float3(.30,.38,.44):float3(.50,.40,.22);c=lerp(c,lc*(1-.25*frac(f*9)*saturate(1-fw.y*12)),la);c=lerp(c,c*1.13,ra);c=lerp(c,fe,g);
  float gi=R(b,.23)*Z(f,.30,1.0);float gs=step(.5,frac(b*26))*saturate(1-fw.x*22)+.45*saturate(fw.x*22);c=lerp(c,float3(.02,.021,.024),gi*gs*.85);c*=1-.14*Z(f,2.95,3.1);}
}else if(v<-35){float q=step(.5,frac(u));c=lerp(c,float3(.86,.83,.75),q*step(.25,frac(S*13.7)));
}else if(v<-25){float f=v+30;float bar=max(step(.62,frac(u*1.)),step(.84,f));float k=saturate(1-fw.x*1.5);c=lerp(float3(.30,.27,.22),float3(.018,.019,.022),lerp(.6,bar,k));float bl=step(.66,frac(sin(floor(u/6.)*91.7+S*313.)*4375.));float n=frac(sin(dot(floor(float2(u*2.2,f*7)),float2(12.98,78.2)))*43758.5);
 float3 bf=n<.36?float3(.09,.24,.06):n<.64?float3(.75,.06,.08):n<.82?float3(.85,.22,.42):float3(.9,.55,.08);c=lerp(c,bf,bl*step(.45,f+.25*n));
}else if(v<-15){float f=v+20;float a=R(b,.27)*Z(f,.35,2.55);float g=R(b,.17)*Z(f,.55,2.2);c*=1-.10*step(.9,frac(f*3.))*saturate(1-fw.y*5);c=lerp(c,float3(.68,.62,.50),a);c=lerp(c,glas,g);}
'''
m=neu('M_Haus'); m.set_editor_property('used_with_instanced_static_meshes',True); uv2=ex(m,u.MaterialExpressionTextureCoordinate,coordinate_index=1); s2=ex(m,u.MaterialExpressionComponentMask,r=True,g=False,b=False,a=False); E.connect_material_expressions(uv2,'',s2,'')
HAV="""float3 vv=V.rgb;float zie=step(.17,vv.r-vv.g);float zink=step(vv.r,vv.b+.015);
if(zie>.5){LIES(Ziegel,2.4,.55,1.)}else if(zink>.5){LIES(Lack,3.0,.5,1.)}else{LIES(Putz,2.6,.6,.55)LIES(Platten,4.2,.22,.45)}
float tm=t.r;float3 roh=pow(max(V.rgb,0),2.2);"""
k=relief(m,HAV+HA.replace('float r=','float r=').replace('#define R(','#define R(')+"""float gleich=saturate(1-length(c-roh)*14);c*=lerp(1,zie>.5?.35+1.3*tm:.5+tm,gleich);g*=gleich;ro=lerp(.35,zink>.5?.5:.88,gleich);""",['Ziegel','Lack','Putz','Platten'],[('V',ex(m,u.MaterialExpressionVertexColor)),('U',ex(m,u.MaterialExpressionTextureCoordinate)),('S',s2)]); anfarbe(m,k); zu(konst(m,.3),P.MP_SPECULAR); fertig(m)
N='''struct H{float h(float3 p){return frac(sin(dot(p,float3(127.1,311.7,74.7)))*43758.5453);}
float n(float3 p){float3 i=floor(p),f=frac(p);f=f*f*(3-2*f);return lerp(lerp(lerp(h(i),h(i+float3(1,0,0)),f.x),lerp(h(i+float3(0,1,0)),h(i+float3(1,1,0)),f.x),f.y),lerp(lerp(h(i+float3(0,0,1)),h(i+float3(1,0,1)),f.x),lerp(h(i+float3(0,1,1)),h(i+1),f.x),f.y),f.z);}
float fb(float3 p){return n(p)*.5+n(p*2.1+7)*.27+n(p*4.3+3)*.15+n(p*8.7)*.08;}};H q;'''
m=neu('M_Grund')
GR=N+"""float3 v=V.rgb;c=pow(max(v,0),2.2);float2 q2=float2(p.x*.8-p.y*.6,p.x*.6+p.y*.8);float gras=saturate((v.g-max(v.r,v.b))*9);float was=saturate((v.b-v.r)*5)*(1-gras)*step(v.r,.4);
float asph=step(v.g,.52)*step(abs(v.r-v.b),.07)*(1-was);float kies=saturate((v.r-v.b-.17)*40)*step(.7,v.g);float gm=q.fb(float3(p.xy*.045,1)),mi=q.fb(float3(p.xy*.6,4));
#define ZWEI(T,s,k) float4 x_=T.Sample(T##Sampler,p.xy/(s));float4 y_=T.Sample(T##Sampler,q2/((s)*2.7));float2 gx=(x_.gb*2-1)*(k);float2 gy=(y_.gb*2-1)*(k)*.5;g=float3(gx+float2(gy.x*.8+gy.y*.6,-gy.x*.6+gy.y*.8),0)*step(.7,abs(n.z));t=x_*.68+y_*.32;
if(was>.5){float2 a=p.xy/7,b=q2/11;float z=Z*.035;float4 x=Wasser.Sample(WasserSampler,a+z),y=Wasser.Sample(WasserSampler,b-z*.8),k=Wasser.Sample(WasserSampler,p.xy/2.3+z*2.3);g=float3((x.gb+y.gb-1)*.55+(k.gb*2-1)*.22,0);float h=(x.r+y.r)*.5;c*=.62+.35*gm+.75*(h-.35);c+=.22*smoothstep(.60,.72,h)*smoothstep(.55,.8,k.r);ro=.06;}
else if(gras>.5){ZWEI(Gras,1.9,.95)c*=(.62+.62*gm)*(.30+1.4*t.r);c*=lerp(float3(.84,.95,.78),float3(1.2,1.06,.8),t.a);c=lerp(c,c*float3(1.42,1.12,.55),saturate(gm*2.6-1.2)*.65);c*=1+(mi-.5)*.5;ro=.86;}
else if(asph>.5){ZWEI(Asphalt,2.6,.55)c*=(.86+.28*gm)*(.30+1.4*t.r)*(1+(mi-.5)*.25);ro=.80;}
else if(kies>.5){ZWEI(Kies,2.2,.75)c*=(.86+.26*gm)*(.42+1.16*t.r)*(1+(mi-.5)*.35);c*=lerp(float3(.95,.98,1.04),float3(1.05,1.0,.93),t.a);ro=.92;}
else if(abs(n.z)<.7){LIES(Platten,3.2,.6,1.)c*=.45+1.1*t.r;ro=.88;}
else if(v.r>.9){ZWEI(Asphalt,2.6,.4)c*=.55+.9*t.r;}
else{ZWEI(Platten,3.6,.5)t.r=x_.r;g=float3(gx,0);c*=(.88+.22*gm)*(.42+1.16*t.r)*(1+(mi-.5)*.22);ro=.84;}"""
k=relief(m,GR,['Gras','Asphalt','Kies','Platten','Wasser'],[('V',ex(m,u.MaterialExpressionVertexColor)),('Z',ex(m,u.MaterialExpressionTime))]); anfarbe(m,k); zu(konst(m,.35),P.MP_SPECULAR); fertig(m)
m=neu('M_Garten')
k=relief(m,N+"""float3 v=V.rgb;c=pow(max(v,0),2.2);float gm=q.fb(p*.4),mi=q.fb(p*2.3);float gras=step(.45,saturate((v.g-max(v.r,v.b))*6)+(mi-.5)*.9)*step(.75,n.z);
if(gras>.5){LIES(Gras,1.9,.95,1.)c=float3(.16,.39,.076)*(.62+.62*gm)*(.30+1.4*t.r);c*=lerp(float3(.84,.95,.78),float3(1.2,1.06,.8),t.a);ro=.86;}
else{float3 e=lerp(c,float3(.17,.085,.035),saturate((v.g-v.r)*5+.25));LIES(Kies,1.9,1.0,.55)LIES(Kies,.6,.7,.45)float tf=-p.z;if(tf>2.5){float y=tf/7+q.n(p*.35)*.6;float i=floor(y),a=q.h(float3(i,3,1)),b=q.h(float3(i,7,2));float3 ge=lerp(lerp(float3(.34,.27,.18),float3(.22,.23,.26),a),lerp(float3(.38,.18,.10),float3(.46,.41,.32),a),b*.75)*lerp(1.,.65,saturate(tf/400));e=lerp(e,ge,saturate((tf-2.5)*.6));}float la=.5+.5*sin(p.z*19+gm*7);c=e*(.55+.75*gm)*(.30+1.35*t.r)*(1+(mi-.5)*.9)*(.86+.2*la);float st=step(.80,q.n(p*7.3))*step(.55,t.r);c=lerp(c,float3(.36,.33,.29)*(.5+.8*t.r),st*.7);ro=.95;}""",['Gras','Kies'],[('V',ex(m,u.MaterialExpressionVertexColor))]); anfarbe(m,k); zu(konst(m,.2),P.MP_SPECULAR); fertig(m)
m=neu('M_Himmel'); m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('is_sky',True)
zu(hlsl(m,N+'''float3 d=normalize(W-K);float3 c=lerp(Ho,Ob,pow(saturate(d.z*1.25),.62));c=lerp(c,Un,saturate(-d.z*1.6)*St);
if(St>.01){float ne=pow(saturate(q.fb(d*2.3+Sa)*1.75-.55),2.);float n2=pow(saturate(q.fb(d*3.1+Sa*2+9)*1.7-.6),2.);c+=(Ne*ne*.55+Ne.gbr*n2*.35)*St;
for(int i=0;i<3;i++){float s=70+i*55;float3 g=d*s;float3 z=floor(g);float r=q.h(z+i*17);if(r>.955){float3 o=float3(q.h(z+1.3),q.h(z+2.7),q.h(z+4.1))*.6+.2;float a=length(frac(g)-o);float b=smoothstep(.16,.0,a);c+=b*b*lerp(float3(1,.8,.6),float3(.7,.85,1),q.h(z+9))*(.5+2.2*q.h(z+5.5))*St;}}}
return c;''',F3,[('W',ex(m,u.MaterialExpressionWorldPosition)),('K',ex(m,u.MaterialExpressionCameraPositionWS)),('Ob',vec(m,'Oben',(.1,.3,.7,1))),('Ho',vec(m,'Horizont',(.7,.8,.9,1))),('Un',vec(m,'Unten',(0,0,0,1))),('Ne',vec(m,'Nebel',(.3,.1,.5,1))),('St',sca(m,'Sterne',0)),('Sa',sca(m,'Saat',0))]),P.MP_EMISSIVE_COLOR); fertig(m)
# Boden: Muster wiederholt sich je Zehnerstufe, darum laeuft der Zoom ohne Sprung
BO=N+'''float2 p=W.xy/917;float s=0,g=0,ge=0;for(int k=-2;k<=2;k++){float e=k+T;float w=saturate(1-abs(e+.4)/1.7);float fr=pow(10,e);s+=w*q.n(float3(p*fr*1.7,k*0+3.));ge+=w;
float2 a=p*fr;float2 fw=fwidth(a);float2 l=smoothstep(.5-.012-fw*1.5,.5-.012,abs(frac(a)-.5));g+=max(l.x,l.y)*w*saturate(1-max(fw.x,fw.y)*5);}s/=ge;'''
ein=lambda m:[('W',ex(m,u.MaterialExpressionWorldPosition)),('T',sca(m,'Zoom',0))]
FERN='float fe=smoothstep(35,150,length(W.xy)/917);'
m=neu('M_Boden'); m.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
zu(hlsl(m,BO+FERN+'return lerp(A,B,smoothstep(.25,.75,s))*(1-g*.16)*(1-fe);',F3,ein(m)+[('A',vec(m,'FarbeA',(.2,.3,.1,1))),('B',vec(m,'FarbeB',(.3,.4,.15,1)))]),P.MP_BASE_COLOR)
zu(hlsl(m,FERN+'return Ho*fe;',F3,[('W',ex(m,u.MaterialExpressionWorldPosition)),('Ho',vec(m,'Horizont',(.7,.8,.9,1)))]),P.MP_EMISSIVE_COLOR); zu(konst(m,.9),P.MP_ROUGHNESS); zu(konst(m,.1),P.MP_SPECULAR)
zu(hlsl(m,'return step(length(W.xy)/917,D*220)*step(.002,D);',F1,[('W',ex(m,u.MaterialExpressionWorldPosition)),('D',sca(m,'Da',1))]),P.MP_OPACITY_MASK); fertig(m)
m=neu('M_Glas'); m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('two_sided',True); m.set_editor_property('translucency_lighting_mode',u.TranslucencyLightingMode.TLM_SURFACE); zu(vec(m,'Farbe',(.55,.8,.84,1)),P.MP_BASE_COLOR); zu(konst(m,.06),P.MP_ROUGHNESS); zu(konst(m,.09),P.MP_OPACITY); fertig(m)
M={'Glas':u.load_asset(Z+'/M_Glas'),'Matt':u.load_asset(Z+'/M_Matt'),'Leucht':u.load_asset(Z+'/M_Leucht'),'Haus':u.load_asset(Z+'/M_Haus'),'Grund':u.load_asset(Z+'/M_Grund')}
def matt(n):
    if n in('SM_Block','SM_Traeger'): return u.load_asset(Z+'/M_Eisen')
    if n.startswith('SM_P_Laub'): return u.load_asset(Z+'/M_Laub')
    if n.startswith('SM_P_Baum') or n in('SM_P_Busch','SM_P_Gras'): return u.load_asset(Z+'/M_Natur')
    if n[:4] in('SM_W','SM_V','SM_M','SM_T','SM_Z','SM_P','SM_I','SM_G') and n not in('SM_Wolke','SM_M0','SM_P_Blume','SM_P_Ente') or n=='SM_Fels': return u.load_asset(Z+'/M_Ding')
    return M['Matt']
for datei in sorted(glob.glob('D:/BuildTheEiffel/Modelle/fbx/*.fbx')):
    n=os.path.basename(datei)[:-4]; ziel='D:/BuildTheEiffel/Content/KZ/Modelle/'+n+'.uasset'
    if not(os.path.exists(ziel) and os.path.getmtime(ziel)>os.path.getmtime(datei)):
        o=u.FbxImportUI()
        for a,b in dict(import_mesh=True,import_as_skeletal=False,import_materials=False,import_textures=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items(): o.set_editor_property(a,b)
        d=o.static_mesh_import_data
        for a,b in dict(combine_meshes=True,vertex_color_import_option=u.VertexColorImportOption.REPLACE,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,auto_generate_collision=False,generate_lightmap_u_vs=False).items(): d.set_editor_property(a,b)
        t=u.AssetImportTask()
        for a,b in dict(filename=datei,destination_path=Z+'/Modelle',destination_name=n,automated=True,replace_existing=True,save=False,options=o).items(): t.set_editor_property(a,b)
        A.import_asset_tasks([t])
    s=u.load_asset(Z+'/Modelle/'+n)
    if not s: u.log_error('KZMODELL FEHLT '+n); continue
    for i,x in enumerate(s.static_materials):
        na=str(x.material_slot_name); s.set_material(i,M['Glas' if 'Glas' in na else 'Leucht' if 'Leucht' in na else 'Haus' if 'Haus' in na else 'Grund' if 'Grund' in na else 'Matt'] if any(q in na for q in('Glas','Leucht','Haus','Grund')) else matt(n))
    if n.startswith('SM_S_') or n=='SM_P_Fern':
        u.KzWerkzeug.volle_uv(s)
    if n=='SM_Himmel': s.set_material(0,u.load_asset(Z+'/M_Himmel'))
    u.EditorAssetLibrary.save_loaded_asset(s,False)
    b=s.get_bounding_box(); u.log(f'KZMODELL {n} x {b.min.x:.0f}..{b.max.x:.0f} y {b.min.y:.0f}..{b.max.y:.0f} z {b.min.z:.0f}..{b.max.z:.0f} '+','.join(str(x.material_slot_name) for x in s.static_materials))
for datei in sorted(glob.glob('D:/BuildTheEiffel/Modelle/bilder/*.png')):
    n=os.path.basename(datei)[:-4]; ziel='D:/BuildTheEiffel/Content/KZ/Bilder/'+n+'.uasset'
    if os.path.exists(ziel) and os.path.getmtime(ziel)>os.path.getmtime(datei): continue
    t=u.AssetImportTask()
    for a,b in dict(filename=datei,destination_path=Z+'/Bilder',destination_name=n,automated=True,replace_existing=True,save=False).items(): t.set_editor_property(a,b)
    A.import_asset_tasks([t]); x=u.load_asset(Z+'/Bilder/'+n)
    x.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_EDITOR_ICON); x.set_editor_property('lod_group',u.TextureGroup.TEXTUREGROUP_UI); x.set_editor_property('mip_gen_settings',u.TextureMipGenSettings.TMGS_NO_MIPMAPS); u.EditorAssetLibrary.save_loaded_asset(x,False); u.log('KZTEXTUR '+n)
for datei in sorted(glob.glob('D:/BuildTheEiffel/Modelle/ton/*.wav')):
    n=os.path.basename(datei)[:-4]; ziel='D:/BuildTheEiffel/Content/KZ/Ton/'+n+'.uasset'
    if os.path.exists(ziel) and os.path.getmtime(ziel)>os.path.getmtime(datei): continue
    t=u.AssetImportTask()
    for a,b in dict(filename=datei,destination_path=Z+'/Ton',destination_name=n,automated=True,replace_existing=True,save=False).items(): t.set_editor_property(a,b)
    A.import_asset_tasks([t]); x=u.load_asset(Z+'/Ton/'+n)
    if not x: u.log_error('KZFEHLER Ton '+n); continue
    x.set_editor_property('looping',n.startswith('schleife_')); u.EditorAssetLibrary.save_loaded_asset(x,False); u.log('KZTON '+n)
if not u.EditorAssetLibrary.does_asset_exist(Z+'/Start'):
    s=u.get_editor_subsystem(u.LevelEditorSubsystem); s.new_level(Z+'/Start'); s.save_current_level()
u.log('KZINHALTE fertig')
