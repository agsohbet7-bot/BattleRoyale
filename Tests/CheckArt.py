from pathlib import Path
from struct import unpack, iter_unpack
from math import isfinite
import json
root=Path(__file__).resolve().parents[1]
counts=json.loads((root/'Design/Geometry.json').read_text())
assert len(counts)==60
assert all(x in counts for x in "M416 AKM SCARL M249 AWM M24 P92 Sahil9 Tufan12 Enduro Sedan Rover Sentinel Tracked Strider Atlas Parachute House Hall Bridge Crate".split())
for style in range(4):
    for key in ('Body','Arm','Glove','Thigh','Boot','Head'):
        assert key+str(style) in counts
with (root/'Content/Field/Kit.khm').open('rb') as kit:
    assert unpack('<4sI',kit.read(8))==(b'KHM7',len(counts))
    for name,(vertices,faces) in counts.items():
        tag,n,m=unpack('<24sII',kit.read(32))
        assert tag.rstrip(b'\x00').decode()==name and n==vertices and m==faces*3
        for x,y,z,a,b,c,r,g,blue,mat in iter_unpack('<3f3b4B',kit.read(n*19)):
            assert isfinite(x+y+z) and a*a+b*b+c*c>10000
        assert max(unpack(f'<{m}H',kit.read(m*2)))<n
    assert not kit.read(1)
print("KHM7 verified:",len(counts),"models,",sum(v[1] for v in counts.values()),"triangles")
