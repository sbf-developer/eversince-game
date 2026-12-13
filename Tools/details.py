"""Generate small local-space meshes for the coast. Units are centimetres."""
import math
import random
import struct
from pathlib import Path

verts, indices = [], []
rng = random.Random(351)
gold, iron, wood = (208,109,25), (22,30,39), (56,22,9)


def face(points, color):
    start = len(verts)
    verts.extend((*p, *color, 0, 0, 0) for p in points)
    for i in range(2, len(points)):
        indices.extend([start, start+i, start+i-1])


def lathe(levels, color, sides=10, x=0, y=0):
    def ring(r,z):
        return [(x+r*math.cos(i*math.tau/sides), y+r*math.sin(i*math.tau/sides), z)
                for i in range(sides)]
    lower = ring(*levels[0])
    face(lower[::-1], color)
    for level in levels[1:]:
        upper = ring(*level)
        for i in range(sides):
            face([lower[i-1],lower[i],upper[i],upper[i-1]], color)
        lower = upper
    face(lower,color)


def save(name):
    buf = struct.pack('<4sII', b'EVM1', len(verts), len(indices))
    buf += b''.join(struct.pack('<fffBBBBHH', *v) for v in verts)
    buf += struct.pack(f'<{len(indices)}H', *indices)
    (Path(__file__).resolve().parents[1]/'Content'/'Atlas'/(name+'.evm')).write_bytes(buf)
    verts.clear()
    indices.clear()


lathe([(1,0),(1,100)],(110,133,156),8)
save('Tether')
lathe([(8,-10),(10,-7),(9,6),(8,9)],iron)
for z in (-8,4):
    lathe([(10,z),(10.5,z+1),(10,z+2)],gold)
lathe([(4,-8),(4,7),(3,12)],(50,72,81),8,0,-9)
lathe([(4.3,6),(4.3,9)],gold,8,0,-9)
save('Cuff')
lathe([(8,-2),(10,0),(9,3),(7,4)],gold)
lathe([(7,4),(9,18)],(255,154,42),6)
for i in range(6):
    lathe([(1,3),(1,19)],iron,5,9*math.cos(i*math.pi/3),9*math.sin(i*math.pi/3))
lathe([(12,18),(12,20),(3,29),(2,33)],iron,6)
lathe([(3,29),(3,31),(1,34)],gold)
save('Lantern')
for s in (-1,1):
    for x,w,L in [(-2,3,6),(2,2,4.6)]:
        def point(i,f):
            a=i*math.tau/12
            return (x+w*f*math.cos(a),s*L*(.53+.47*f*math.sin(a)),.3)
        for j in range(12):
            face([(x,s*L*.53,.3),point(j,.8),point(j+1,.8)],(15,138,183) if j%3 else (11,77,118))
            face([point(j,.8),point(j,1),point(j+1,1),point(j+1,.8)],iron)
    face([(-3,0,0),(2,s*.6,0),(3,0,.4)],gold)
save('Butterfly')
for j in range(32):
    x,y=rng.uniform(-50,50),rng.uniform(-50,50)
    h=rng.uniform(15,49)
    for k in range(4):
        a=k*1.57+j
        dx,dy=math.cos(a),math.sin(a)
        base=[(x-dy*2,y+dx*2,-4),(x+dy*2,y-dx*2,-4)]
        mid=[(x+dx*6+dy,y+dy*6-dx,h*.6),(x+dx*6-dy,y+dy*6+dx,h*.6)]
        face(base+mid,(12,36,6))
        face(mid+[(x+dx*21,y+dy*21,h)],(58,85,12))
    if j%3==0:
        lathe([(.5,0),(.35,h)],(31,70,7),4,x,y)
        for k in range(6):
            a=k*math.pi/3
            face([(x,y,h),(x+5*math.cos(a),y+5*math.sin(a),h+3),
                  (x+5*math.cos(a+.9),y+5*math.sin(a+.9),h+3)],(175,144,234) if j%2 else (248,192,60))
save('Meadow')
