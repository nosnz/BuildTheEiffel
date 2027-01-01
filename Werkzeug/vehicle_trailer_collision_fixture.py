"""Deterministic geometry fixtures for trailer collision, independent of Unreal.
This is a candidate design validation, not an engine regression test.
"""
from math import cos,sin,atan2,pi,hypot,ceil

def rot(x,y,a):
    a*=pi/180;return (x*cos(a)-y*sin(a),x*sin(a)+y*cos(a))
def add(a,b):return (a[0]+b[0],a[1]+b[1])
def rect(x,y,hx,hy):return [(x-hx,y-hy),(x+hx,y-hy),(x+hx,y+hy),(x-hx,y+hy)]
def angle(a,b):return ((a-b+180)%360)-180

def pose(truck,g,oldaxle):
    hitch=add(truck,rot(-1.95,0,g))
    d=(hitch[0]-oldaxle[0],hitch[1]-oldaxle[1]);n=hypot(*d)
    t=g if n<.2 or n>4 else g+max(-72,min(72,angle(atan2(d[1],d[0])*180/pi,g)))
    return add(hitch,rot(-1.7,0,t)),t

def body_shapes(axle,g):
    # Bed has 1.95-m floor plus framing; tire/hub envelopes reach +/-0.885 m.
    shapes=[rect(0,0,.98,.727),rect(0,.82,.291,.065),rect(0,-.82,.291,.065),[(1.77,0),(.9,.53),(.9,-.53)]]
    return [[add(axle,rot(x,y,g)) for x,y in shape] for shape in shapes]

def pen(a,b):
    out=float('inf')
    for poly in (a,b):
        for (x,y),(xx,yy) in zip(poly,poly[1:]+poly[:1]):
            d=hypot(xx-x,yy-y);n=(-(yy-y)/d,(xx-x)/d)
            ap=[u*n[0]+v*n[1] for u,v in a];bp=[u*n[0]+v*n[1] for u,v in b]
            # Separation distance if overlapping, including complete containment.
            q=min(max(ap)-min(bp),max(bp)-min(ap))
            if q<=0:return 0
            out=min(out,q)
    return out

def overlap(axle,g,wall):return max(pen(shape,wall) for shape in body_shapes(axle,g))
def swept(start,sg,target,tg,axle,wall):
    n=max(1,ceil(hypot(target[0]-start[0],target[1]-start[1])/.15),ceil(abs(angle(tg,sg))/3))
    old=axle;oldg=pose(start,sg,old)[1];oldpen=overlap(old,oldg,wall);safe=0
    for i in range(1,n+1):
        f=i/n;v=(start[0]+f*(target[0]-start[0]),start[1]+f*(target[1]-start[1]));g=sg+f*angle(tg,sg)
        cand,cg=pose(v,g,old);p=overlap(cand,cg,wall)
        # Do not enter obstacles; if an older save starts overlapping, permit decreasing penetration.
        if p>1e-8 and p>=oldpen-1e-8:break
        safe=i;old,oldg,oldpen=cand,cg,p
    return safe/n,old,oldg

def main():
    start=(0,0);axle=(-3.65,0);wall=rect(-5.3,0,.3,.6)
    assert overlap(axle,0,wall)==0
    candidate,cg=pose((-.5,0),0,axle)
    assert overlap(candidate,cg,wall)>0
    # Original van-only circles remain well short of the wall at candidate.
    assert -.5-1.3-1.08>-5
    f,a,g=swept(start,0,(-.5,0),0,axle,wall)
    assert 0<f<1 and overlap(a,g,wall)==0
    # Leaving a blocked/overlapping old save is allowed, and normal unobstructed reversing remains free.
    assert swept((-.5,0),0,(.1,0),0,candidate,wall)[0]==1
    assert swept(start,0,(-.5,0),0,axle,rect(-5.3,4,.3,.6))[0]==1
    # Wheel envelope extends outside load-bed side and must be included.
    low_side=rect(-3.65,.85,.1,.015)
    assert pen(body_shapes(axle,0)[0],low_side)==0
    assert overlap(axle,0,low_side)>0
    print('TRAILER_GEOMETRY_FIXTURES_PASS (prototype SAT checks only)')
if __name__=='__main__':main()
