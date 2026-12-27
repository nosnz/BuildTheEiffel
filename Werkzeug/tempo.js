// Nachrechnung der Turmzeiten ab Turm 2: node tempo.js  (Preis- und Wirkungsvarianten der Geraete)
const lg=Math.log10, P=(a,b)=>Math.max(a,b)+lg(1+10**(-Math.abs(a-b)));
function lauf(F,max,Q){ // F = Preisfaktoren je Geraet, max = Hoechststufe, Q = quadratischer Anteil
 const W=[30,40,60,90,120],V=[[800,14,lg(1.4)],[1500,15,lg(1.2)]],C=[350,900,600,6000,2500]; let L=[36,36,36,36,34],up=[4,2],g=[0,0,0,0,0],kA=lg(1.25)*2,kW=[0,0,0,0,0],kL=0,kR=0,geld=4.5,T=1,A=0,t=0,ts=0,aus=[];
 const G=i=>g[4]*lg(1.15)+(i<4?g[0]*lg(1.2)+g[1]*lg(i?1.25:1.1):g[2]*lg(1.3)+g[3]*lg(1.2));
 const roh=i=>lg(.05*L[i])+Math.floor(L[i]/10)*lg(2.3)+kW[i]+up[0]*V[0][2]+G(i)+kA+Math.min(36,20+T)*lg(1.01);
 let teile=0,soll=()=>lg(18038)+3*T; const gr=[.019,.149,.24,.344,.425,.633,.685,.81,.957,1];
 while(t<6*3600&&T<40){ const dt=.5; t+=dt; let m=roh(4); const x=m+lg((60+20*T)*5)-soll(); if(x>0)m-=x*.75; const r=Math.min(m,roh(0),roh(1),roh(2),roh(3)); const d=10**(r+lg(dt)-soll()); teile+=d; geld=P(geld,r+lg(dt)+1+up[1]*lg(1.2)+kL);
  while(A<10&&teile>=gr[A]-1e-9){A++; let z=Math.random()*110; for(const[w,f]of[[24,()=>kA+=lg(1.25)],[6,()=>kA+=lg(1.5)],[22,()=>kW[Math.floor(Math.random()*5)]+=lg(2)],[14,()=>{}],[18,()=>kL+=lg(1.25)],[12,()=>kR+=lg(.85)],[14,()=>geld=P(geld,r+lg(300)+1+kL)]]){z-=w;if(z<=0){f();break}}}
  if(A>=10){A=0;teile=0;T++;aus.push((t-ts)/60);ts=t}
  const zahl=p=>{geld=p>=geld?-9:geld+lg(1-10**(p-geld))};
  if(t%1==0){ V.forEach((v,i)=>{const p=lg(v[0])+up[i]*lg(v[1]); if(geld-.3>=p){zahl(p);up[i]++}}); C.forEach((c,i)=>{const p=lg(c)+g[i]*lg(F[i])+Q*g[i]*g[i]; if(g[i]<max&&geld-.3>=p){zahl(p);g[i]++}});
   for(let n=0;n<200;n++){let e=0;for(let i=1;i<5;i++)if(roh(i)<roh(e))e=i; const p=lg(W[e])+L[e]*lg(1.15)+kR; if(geld<p)break; zahl(p);L[e]++} } }
 return aus.slice(0,16).map(x=>x.toFixed(1)).join(' ')+'  | Tuerme '+T+' Geraete '+g }
const ein=(n,...a)=>{for(let k=0;k<2;k++)console.log(n.padEnd(22),lauf(...a))};
const f0=[20,24,22,26,30]; ein('ohne',f0,0,0); ein('jetzt',f0,99,0); ein('q.1',f0,99,.1); ein('q.25',f0,99,.25); ein('x10',f0.map(x=>x*10),99,0); ein('x10 q.1',f0.map(x=>x*10),99,.1); ein('x50',f0.map(x=>x*50),99,0); ein('x10 max10',f0.map(x=>x*10),10,0);
