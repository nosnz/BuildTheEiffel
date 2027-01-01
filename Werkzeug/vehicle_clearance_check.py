"""Analytical regression for 1.14 wheel geometry against the authored fender.
Sample at both steering locks, intermediate steering, pitch/roll limits and bounce.
This complements, but is not a substitute for, the real in-game visual/controller QA.
"""
from math import sin,cos,hypot,pi
d=pi/180
best=float("inf"); where=None; poses=0; samples=0
for ax in (1.24,-1.22):
 for side in (-1,1):
  for yaw in (-35,-28,-14,0,14,28,35):
   for p in (-3,-1.5,0,1.5,3):
    for r in (-4,-2,0,2,4):
     for h in (-.025,0,.05):
      poses+=1
      f=1.24*abs(sin(p*d))+.86*abs(sin(r*d))
      lim=max(.025,.075+min(0,h))
      k=min(1,lim/max(1e-8,f))
      a,b,t=p*k*d,r*k*d,(yaw if ax>0 else 0)*d
      for u in range(36):
       for v in range(12):
        samples+=1
        U,V=u*pi/18,v*pi/6
        rr=.237+.054*cos(V)
        qx,qy,qz=rr*cos(U),.054*.92*sin(V),rr*sin(U)
        x=ax+qx*cos(t)-qy*sin(t)
        y=side*(.86 if ax>0 else .80)+qx*sin(t)+qy*cos(t)
        z=.29+qz-h
        cz,cx=z*cos(a)+x*sin(a),x*cos(a)-z*sin(a)
        cy,czz=y*cos(b)+cz*sin(b),cz*cos(b)-y*sin(b)
        fy=abs(cy);R,y0,y1=(.49,.53,1.04) if ax>0 else (.45,.69,.97)
        if fy<y0 or fy>y1 or czz<.28: continue
        rad=hypot(cx-ax,czz-.29)
        inner=(R-.022 if fy<y1-.06 else R-.022-.02*(fy-(y1-.06))/.045 if fy<y1-.015 else R-.042-.05*(fy-(y1-.015))/.015)
        clearance=inner-rad
        if clearance<best: best,where=clearance,(ax,side,yaw,p,r,h)
print(f"Wheel poses {poses}; surface samples {samples}; min clearance {best*100:.2f} cm at {where}")
assert best>.025,"Wheel/fender overlap or insufficient clearance"