# Original painterly-material family. Leaves shipped/legacy assets untouched.
# Generate with UnrealEditor-Cmd -run=pythonscript -script=... -NullRHI.
from pathlib import Path
src=Path('D:/BuildTheEiffel/Werkzeug/inhalte.py').read_text(encoding='utf-8-sig')
# Reuse authored material graph definitions, never import meshes/textures or start map.
a=src.index('# ---- Texturen:')
b=src.index('DREI=')
c=src.index("m=neu('M_Glas')")
src=src[:a]+src[b:c]
# Art direction: locally-authored pigment, matte surfaces, soft readable relief.
# Colour ID selection, per-instance tint/glow, masked foliage, moving water,
# procedural city windows, sky/zoom parameters and mine strata all remain intact.
def change(old,new):
    global src
    if old not in src: raise RuntimeError('Missing source anchor: '+old)
    src=src.replace(old,new)
change("p=Z+'/'+n", "n=n.replace('M_','M_Art_',1)\n    p=Z+'/'+n")
# NullRHI cannot compile shader permutations; cooker compiles saved graphs.
change('E.recompile_material(m); u.EditorAssetLibrary.save_loaded_asset(m)', 'assert u.EditorAssetLibrary.save_loaded_asset(m)')
change('f+=(m)*4*(a_.rgb*a_.rgb*w.x+b_.rgb*b_.rgb*w.y+c_.rgb*c_.rgb*w.z);', 'f+=(m)*lerp(1,4*(a_.rgb*a_.rgb*w.x+b_.rgb*b_.rgb*w.y+c_.rgb*c_.rgb*w.z),.82);')
change('g+=(m)*(k)*(w.x*float3', 'g+=(m)*(k)*.85*(w.x*float3')
change('return normalize(N-(d-N*dot(d,N)));','return normalize(N-(d-N*dot(d,N))*.95);')
change('ao+=(m)*(a_.b*w.x+b_.b*w.y+c_.b*w.z);','ao+=(m)*lerp(.35,1,(a_.b*w.x+b_.b*w.y+c_.b*w.z));')
# Softer bark vs brighter leaves, remove photographic-looking foliage texture contrast.
change('c=SATT(c,.8)*.62*lerp(1,f,.95)*lerp(.4,1,ao);','c=SATT(c,.80)*1.15*lerp(1,SATT(f,.55),.85)*lerp(.55,1,ao);')
change('return k*3.4*t.rgb*t.rgb;', 'float gr=step(k.r,k.g*1.02); float l=dot(t.rgb*t.rgb,float3(.27,.58,.15))*3.6; float3 b=lerp(l.xxx,t.rgb*t.rgb*3.6,.55); k=lerp(k*float3(1.35,1.02,1.10),k*float3(1.0,1.03,.78),gr); return k*lerp(lerp(.80,1.12,saturate(l)).xxx,lerp(.72,1.42,saturate(dot(t.rgb,float3(.27,.58,.15))*1.65))*lerp(1,clamp(b/max(l,.2),.7,1.4),.5),gr);')
change('return C*float3(1.0,.95,.35)*.62;', 'return C*lerp(float3(1.0,.72,.74),float3(1.05,1.0,.34),step(C.r,C.g*1.02))*.62;')
change('lerp(.35,1.05,h);','lerp(.50,1.12,h)*float3(.98,1.0,.72);')
# Timber, steel and painted enamel: soft instead of dirty faceted noise.
change('c=SATT(c,.68)*.78*f*lerp(.4,1,ao);ro=.45+.5*rr;', 'c=SATT(c,.78)*.93*lerp(1,f,.95)*lerp(.5,1,ao);ro=.50+.35*rr;')
change('c=SATT(c,.86)*.80*lerp(1,f,.75)*lerp(.5,1,ao);ro=.9;', 'c=SATT(c,.84)*.86*lerp(1,f,.80)*lerp(.5,1,ao);ro=.86;')
change('c=SATT(c,.8)*.66*f*lerp(.5,1,ao);ro=.88;', 'c=SATT(c,.82)*.80*lerp(1,f,.80)*lerp(.55,1,ao);ro=.86;')
change('float ro_=smoothstep(.72,1.05,hh+.25*(1-ao))*.6;', 'float ro_=smoothstep(.78,1.10,hh+.2*(1-ao))*.42;')
change('c=l*float3(1.04,1.,.94)*lerp(1,f,.65)*1.45;c=lerp(c,float3(.17,.075,.035)*f,ro_);Me=lerp(.85,.1,ro_);ro=saturate(.24+.32*rr+ro_*.35);','c=l*float3(1.02,1.00,.97)*lerp(1,f,.60)*1.36;c=lerp(c,float3(.17,.095,.06)*f,ro_);Me=lerp(.82,.14,ro_);ro=saturate(.27+.28*rr+ro_*.3);')
change('c=SATT(c,.80)*.80*lerp(1,SATT(f,.55),.9);float ab=smoothstep(1.25,.55,dot(f,.333))*.35;c=lerp(c,float3(.12,.075,.05),ab);ro=saturate(.28+.45*rr+ab*.3);','c=SATT(c,.91)*.94*lerp(1,SATT(f,.35),.68);float ab=smoothstep(1.02,.58,dot(f,.333))*.24;c=lerp(c,float3(.12,.075,.05),ab);ro=saturate(.30+.34*rr+ab*.3);')
change('dr*.38);ro=lerp(ro,.95,dr*.4);','dr*.28);ro=lerp(ro,.88,dr*.32);')
change('c=SATT(c,.85)*.85*lerp(1,SATT(f,.4),.55)*lerp(.6,1,ao);','c=SATT(c,.85)*.94*lerp(1,SATT(f,.4),.45)*lerp(.7,1,ao);')
change('c=SATT(c,.82)*.80*lerp(1,f,.95)*lerp(.45,1,ao);ro=.93;', 'c=SATT(c,.88)*.89*lerp(1,f,.72)*lerp(.55,1,ao);ro=.92;')
change('sch*.5);','sch*.38);')
# Purposeful ground palette: sandy limestone paths, cool sage grass, slate.
change('f=4*x_.rgb*x_.rgb;rr=x_.a;', 'f=lerp(1,4*x_.rgb*x_.rgb,.86);rr=x_.a;')
change('float2 gx=(x_.rg*2-1)*(k),gy=(y_.rg*2-1)*(k);','float2 gx=(x_.rg*2-1)*(k)*.9,gy=(y_.rg*2-1)*(k)*.9;')
change('ao=lerp(x_.b,y_.b,mx);','ao=lerp(.3,1,lerp(x_.b,y_.b,mx));')
change('float3(.092,.128,.036),float3(.150,.168,.052)','float3(.088,.132,.038),float3(.158,.186,.058)')
change('float3(.082,.080,.078)*f*(.8+.4*gm)','float3(.094,.094,.093)*f*(.86+.28*gm)')
change('float3(.33,.265,.185),float3(.42,.35,.25)','float3(.33,.262,.180),float3(.44,.365,.262)')
change('c*=lerp(1,float3(.66,.60,.54),fe*.8);','c*=lerp(1,float3(.66,.59,.52),fe*.72);')
change('pf*.9);ro=lerp(lerp(.95,.72,fe),.05,pf);','pf*.70);ro=lerp(lerp(.95,.74,fe),.10,pf);')
change('un*(1-pf)*.8','un*(1-pf)*.62')
change('float gm_=.86+.20*sin','float gm_=.92+.13*sin')
change('c=e*f*(.6+.7*gm)*lerp(.35,1,ao)*(.9+.14*sin(p.z*19+gm*7));','c=e*lerp(1,f,.85)*(.72+.52*gm)*lerp(.45,1,ao)*(.94+.10*sin(p.z*4.4+gm*5));')
change('co*lerp(1,4*t.rgb*t.rgb,.8)','co*lerp(1,4*t.rgb*t.rgb,.65)')
# Sky: preserve actual cloud texture but read as soft gouache shapes against a vivid blue/cream gradient.
change('c=lerp(c,fo*HS*min(nt,1.6),smoothstep(-.005,.03,d.z)*(1-St*.85));','float3 foto=fo*HS*min(nt,1.6);c=lerp(c,lerp(c,foto,.88),smoothstep(-.005,.16,d.z)*(1-St*.85));')
change('float3 glas=float3(.045,.062,.085);','float3 glas=float3(.050,.066,.084);float tief=0;')
change('else if(mod>0){float g=R(b,.44)*Z(f,.75,2.55);c=lerp(c,glas*(1+.8*r),g);}','else if(mod>0){float g=R(b,.37)*Z(f,.95,2.45);float ra=R(b,.42)*Z(f,.88,2.53);float mi=1-R(b,.022);float q=1-Z(f,1.98,2.05);float laib=max(smoothstep(.45,0.,2.45-f),smoothstep(.10,0.,b+.37));float3 vo=lerp(float3(.52,.49,.43),float3(.30,.31,.32),step(.5,frac(r*7.)));float ro2=step(.60,r)*step(2.45-(.25+1.1*frac(r*13.)),f);float3 gl=lerp(glas*(.8+.9*r),vo*.62,ro2);gl*=1-.55*laib;c=lerp(c,float3(.50,.49,.46),ra);c=lerp(c,lerp(float3(.42,.42,.41),gl,mi*q),g);c*=1+.10*Z(f,.74,.86)-.20*Z(f,.60,.74)*R(b,.42);tief=g;}')
change('float3 fe=lerp(float3(.62,.60,.55),glas*(1+1.1*r),sp*(1-q));','float laib=max(smoothstep(.34,0.,2.5-f),smoothstep(.07,0.,b+.19));float vh=step(.35,r)*smoothstep(.10,.13,abs(b))*Z(f,.34,2.5);float3 gs2=lerp(glas*(.75+1.2*r),float3(.50,.47,.41)*(.72+.28*cos(b*190.)*saturate(1-fw.x*40)),vh*.8);gs2*=1-.62*laib;float3 fe=lerp(float3(.60,.58,.53),gs2,sp*(1-q));')
change('c*=1-.14*Z(f,2.95,3.1);}','float sims=Z(f,2.90,3.02);c=lerp(c,c*1.16,sims*(1-gi));c*=1-.34*Z(f,2.76,2.90)*(1-g);c*=1-.20*Z(f,.10,.22)*R(b,.26);c=lerp(c,c*1.15,R(b,.25)*Z(f,2.50,2.66));tief=g*.8;}')
change('xxx,k,.82);','xxx,k,.74);')
# Turmeisen: gestrichenes Metall, kein Holz. Wenig Streifen, dafuer Glanz und Nahtschatten
change('c=SATT(c,.85)*.85*f*lerp(.6,1,ao);ro=.45+.35*rr;','c=SATT(c,.92)*1.18*lerp(1,SATT(f,.15),.34)*lerp(.72,1,ao);g*=.45;ro=.34+.26*rr;')
exec(compile(src,'art_materialien_from_original','exec'))
u.log('KZ_ART_MATERIALS_COMPLETE')
