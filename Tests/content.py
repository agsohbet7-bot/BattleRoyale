"""Run with stock Python 3. Tests source geometry, not the Unreal Editor."""
import collections
import json
import math
import sys
from pathlib import Path
project=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(project/'Art'))
from northshore import build, height
from forms import cross,sub
from operators import prefix
from equipment import vehicles, weapons

def verify():
    from radar import chart
    assert chart()==(project/'Source/BattleRoyale/BRMap.inl').read_text()
    models,placements,markers=build()
    print('Mesh definitions',len(models),'Static placements',len(placements),'Gameplay markers',len(markers))
    counts=collections.Counter(i.key for i in markers)
    assert counts['Start']>=2
    assert all(counts[key]>0 for key in vehicles+['Loot0','Loot1','Loot2'])
    assert all(a.key in models for a in placements)
    assert all(s in models for s in vehicles+weapons+['Medkit','Ammo','Energy','Chute'])
    assert all(prefix(f,k)+x in models for f in (True,False) for k in range(4)
               for x in ['Body','ThighL','ThighR','ShinL','ShinR'])
    tiles=[p for p in placements if p.key.startswith('Land_')]
    assert len(tiles)==64
    assert len({(p.x,p.y) for p in tiles})==64
    for tile in tiles:
        for x,y,z in models[tile.key].verts:
            assert -2000<=x+tile.x<=2000 and -2000<=y+tile.y<=2000
            assert abs(height(x+tile.x,y+tile.y)-z)<1.e-5
    triangles=0
    for key,m in models.items():
        assert m.verts and all(math.isfinite(c) for p in m.verts for c in p)
        for (a,b,c),color in m.tris():
            assert 0<=min(a,b,c)<=max(a,b,c)<len(m.verts)
            assert len(color)==6 and 0<=int(color,16)<=0xffffff
            ab,ac=sub(m.verts[b],m.verts[a]),sub(m.verts[c],m.verts[a])
            assert math.hypot(*cross(ab,ac))>1.e-10,key
            triangles+=1
    print('Non-degenerate triangles',triangles,'including base terrain, excluding duplicate instances')
    for i,m in enumerate(markers):
        assert all(math.dist(m[1:4],other[1:4])>3 for other in markers[:i]),m
        below=height(m.x,m.y)
        if m.key=='Boat':
            assert below<-1
            assert any(p.key=='Pier' and abs(m.x-p.x)<12 and abs(m.y-p.y)<30 for p in placements)
        else: assert below>=0 and abs(m.z-below)<.3,m
        if m.key in ('Start',*vehicles) or m.key.startswith('Loot'):
            for item in placements:
                if m.key.startswith('Loot') and item.key in ('House','Cabin','Hangar') and m.z>item.z+.1: continue
                if item.key not in ('Lamp','House','Hangar','Cabin','Rust','Blue','Crane','Pine','Fir','Rock','Rye'): continue
                dx,dy=m.x-item.x,m.y-item.y
                if abs(dx)>40 or abs(dy)>30: continue
                ex=abs(dx*math.cos(item.angle)+dy*math.sin(item.angle))
                ey=abs(dy*math.cos(item.angle)-dx*math.sin(item.angle))
                size={'House':(5,4),'Cabin':(5,4),'Hangar':(12,7),'Rye':(35,23),'Rust':(3,1.25),'Blue':(3,1.25)}.get(item.key,(2,2))
                assert ex>size[0]+1.2 or ey>size[1]+1.2,(m,item)
    print('Spawn, vehicle and ground checks passed',counts)
    project_settings=json.loads((project/'BattleRoyale.uproject').read_text())
    assert project_settings['EngineAssociation']=='5.6'
    assert 'GameDefaultMap=/Game/Northshore/Maps/NS_Island' in (project/'Config/DefaultEngine.ini').read_text()
    for src in (project/'Source/BattleRoyale').glob('*.h'):
        s=src.read_text()
        if 'UCLASS(' in s:
            includes=[line for line in s.splitlines() if line.startswith('#include ')]
            assert includes[-1]=='#include "'+src.stem+'.generated.h"'
if __name__=='__main__': verify()
