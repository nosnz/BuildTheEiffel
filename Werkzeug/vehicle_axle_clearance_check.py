"""Conservative analytical check of axle endcaps versus wheel faces.
Run without launching Unreal. Compare the old .90 m half-length with the
revised source. Actual renders under full lock remain part of release QA.
"""
from pathlib import Path
from math import sin, cos, pi
import re
root=Path(__file__).resolve().parents[1]
source=(root/'Modelle/art_ente2.py').read_text(encoding='utf-8-sig')
body=(root/'Source/Niete/KzGarten.cpp').read_text(encoding='utf-8-sig')
assert 'Rad(O, G, 1.24, S * .86' in body and 'Rad(O, G, -1.22, S * .80' in body
m=re.search(r'for x,half in \(\(1\.24,([.\d]+)\),\(-1\.22,([.\d]+)\)\)',source)
assert m, 'Axle-source geometry no longer matches the test'
front,rear=map(float,m.groups())
# Smallest face distance of the 0.068 m-wide solid rim offset by 0.003 m.
assert 'm.zyl((0,.003,0),.188,.068' in source
face=.068/2-.003
for x,w,new in ((1.24,.86,front),(-1.22,.80,rear)):
    worst=[]
    for half in (.90,new):
        maxp=float('-inf'); poses=points=0
        for side in (-1,1):
            for steer in (-35,-28,-14,0,14,28,35) if x>0 else (0,):
                for pitch in (-3,-1.5,0,1.5,3):
                    for roll in (-4,-2,0,2,4):
                        for lift in (-.025,0,.05):
                            poses+=1
                            d=pi/180
                            f=1.24*abs(sin(pitch*d))+.86*abs(sin(roll*d))
                            k=min(1,max(.025,.075+min(0,lift))/max(1e-8,f))
                            a,b,t=pitch*k*d,roll*k*d,steer*d
                            for sample in range(72):
                                points+=1
                                u=sample*pi/36
                                # Shaft radius .032 m; circular sampling overestimates the decagonal cap.
                                px,py,pz=x+.032*cos(u),side*half,.29+.032*sin(u)
                                cy=py*cos(b)-pz*sin(b); cz=pz*cos(b)+py*sin(b)
                                cx=px*cos(a)+cz*sin(a)
                                outward=side*(-(cx-x)*sin(t)+(cy-side*w)*cos(t))
                                maxp=max(maxp,outward)
        worst.append(maxp)
        print(f'{"front" if x>0 else "rear"}: half width {half:.3f} m; {poses} poses; {points} cap samples; outer projection {1000*maxp:.1f} mm (rim face >= {face*1000:.1f} mm)')
    assert worst[0]>face, 'Expected old axle penetration not reproduced'
    assert worst[1]<face-.01, 'Axle cap must stay at least 10 mm inside the rim face'
print('AXLE_CLEARANCE_CHECK_PASS (geometry estimate, visual check still required)')
