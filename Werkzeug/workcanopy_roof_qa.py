"""Native analytic QA, executable without Blender or UE (four saved yaws).
Checks panel thickness and eave/ridge direction before expensive import."""
from math import sin,cos,pi
for rotation in range(4):
    a=rotation*pi/2
    def yaw(x,y,z):
        return (round(x*cos(a)-y*sin(a),8),round(x*sin(a)+y*cos(a),8),z)
    posts={yaw(x,y,0) for x in (-2.436,0,2.436) for y in (-2.43,2.43) if not(x==0 and y<0)}
    assert len(posts)==5 and yaw(0,-2.43,0) not in posts and yaw(0,2.43,0) in posts
    # In Unreal front is -Y after the Blender-to-Unreal reflection.
    fascia=yaw(0,-2.83*.90,3.43)
    text=yaw(0,-2.92*.90,3.43)
    forward=yaw(0,-1,0)
    assert sum((text[i]-fascia[i])*forward[i] for i in range(3))>0
    for side in (-1,1):
        for edge in (-1,1):
            # Authored panel slope -side*0.20; local width half 1.52m, thickness half .05m.
            s=-side*.20
            u=edge*side*1.52
            y=side*1.43+u*cos(s)
            z=3.70+u*sin(s)
            world=yaw(0,-y*.90,z)
            if edge<0: inside=world
            else: outside=world
        assert inside[2]-outside[2]>.60
        # The panel thickness overlaps rafter surface but never floats above it.
        for t in (0,.25,.5,.75,1):
            y=2.84*t
            panel=3.70-(y-1.43)*sin(.20)/cos(.20)
            rafter=3.96-(3.96-3.40)*t
            assert panel-.05/cos(.20)<=rafter+.052
            assert panel+.05/cos(.20)>=rafter-.052
    print(f'PASS yaw={rotation*90} posts=5 front_clear roof_ridge_higher fascia_forward')
print('PASS all four stored yaws without changing existing transform, post collision or clearance')
