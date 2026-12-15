"""Exercise the runtime schedule and its contract with the Unreal arena, without UE."""
import re
import sys
from pathlib import Path
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'Tools/Hotel'))
from route import FINISH, parts, lamps, header

source=root/'Source/StealTheNoise'
assert (source/'HotelFinish.generated.inl').read_text()==header(), "Regenerate the runtime schedule"
arena=(source/'NoiseGameMode.cpp').read_text()
assert '#include "HotelFinish.generated.inl"' in arena
assert 'HotelFinish::Pieces' in arena and 'HotelFinish::Lights' in arena
assert 'Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision)' in arena
assert set(FINISH)=={p[0] for p in parts}
for _,_,size in parts:
    assert min(size)>0
layout=(source/'HotelLayout.h').read_text()
def vectors(name):
    block=layout.split('FVector '+name+'[] = {')[1].split('};')[0]
    return [tuple(map(float,p.split(','))) for p in re.findall(r'FVector\(([^)]+)\)',block)]
structure=[(n,tuple(map(float,p.split(','))),tuple(map(float,s.split(','))))
           for n,p,s in re.findall(r'\{TEXT\("([^"]+)"\), FVector\(([^)]+)\), FVector\(([^)]+)\)',layout)]
assert len(structure)>=10
def clear(pos):
    # Conservative standing capsule bounding box at a point on the walking surface.
    x,y,z=pos
    for mat,(px,py,pz),(w,d,h) in parts+structure:
        if abs(x-px)<w/2+42 and abs(y-py)<d/2+42:
            assert pz+h/2 <= z+3 or pz-h/2 >= z+192, (pos,mat,(px,py,pz))

for x,y,z in vectors('Starts')+vectors('LiftArrivals'):
    clear((x,y,360 if z>360 else 0))
# Walk from upper arrival below the screen, past its east edge, then to extraction.
route=[(-390,180),(-390,-160),(520,-160),(520,485)]
for (x,y),(tx,ty) in zip(route,route[1:]):
    for i in range(101):
        clear((x+(tx-x)*i/100,y+(ty-y)*i/100,360))
# From either start to the desk, around the lower screen to the lift.
def walk(points,z):
    for (x,y),(tx,ty) in zip(points,points[1:]):
        for i in range(101):
            clear((x+(tx-x)*i/100,y+(ty-y)*i/100,z))

for x,y,z in vectors('Starts'):
    walk([(x,y),(-270,-180),(-270,-275),(-270,-180),(-850,-180),(-850,180)],0)
# Two distinct returns around the acoustic screen from a position in reach of the radio.
walk([(-390,180),(-390,-487),(-650,-487),(-929,-487),(-929,-160),(-390,-160)],360)
walk([(-650,-487),(-390,-487),(-390,-160),(520,-160),(520,485)],360)
for stand,station in zip([(-850,180,96),(-390,180,456),(-270,-275,96),(520,485,456),(-650,-487,456)],vectors('Stations'),strict=True):
    assert sum((a-b)**2 for a,b in zip(stand,station))<240**2
    for step in range(101):
        eye=(stand[0],stand[1],stand[2]+54)
        point=[a+(b-a)*step/100 for a,b in zip(eye,station)]
        for name,center,size in structure:
            assert not all(abs(a-b)<=w/2 for a,b,w in zip(point,center,size)), (name,point)
assert len(parts)<=520 and len(FINISH)<=12 and len(lamps)<=22
assert all(0<radius<=580 and 2500<=kelvin<=3500 for _,_,kelvin,radius in lamps)
# Every interaction point has a nearby fixture on its own floor.
for x,y,z in vectors('Stations'):
    assert any(abs(p[2]-z)<190 and sum((a-b)**2 for a,b in zip((x,y,z),p))<r*r
               for p,l,k,r in lamps)
print(f'PASS: {len(parts)} finish pieces, {len(lamps)} practicals, {len(FINISH)} finishes; starts, arrivals, upper escape path and station lighting')
