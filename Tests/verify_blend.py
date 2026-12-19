"""blender -b -P Tests/verify_blend.py -- path/to/deliverables"""
from pathlib import Path
from collections import Counter
import bpy, sys

root=Path(sys.argv[-1]).resolve()
bpy.ops.wm.open_mainfile(filepath=str(root/'Northshore-Models.blend'))
arms=[o for o in bpy.data.objects if o.type=='ARMATURE']
assert len(arms)>=8 and all(len(a.data.bones)==7 for a in arms)
for obj in arms:
    assert len([o for o in obj.children if o.parent_type=='BONE'])==6
for obj in ['AKM','SCAR_L','SMG','Shotgun','Sniper','Pistol','Chute','Offroad','Sedan','Motorcycle','Boat']:
    assert len(bpy.data.meshes[obj].polygons)>16
assert len(bpy.data.actions)>=8
print('BLENDER MODEL CHECK',len(arms),'armatures,',len(bpy.data.actions),'actions',flush=True)
bpy.ops.wm.open_mainfile(filepath=str(root/'Northshore-Island.blend'))
counts=Counter(o.data.name for o in bpy.data.objects if o.type=='MESH')
assert sum(v for k,v in counts.items() if k.startswith('Land_'))==64
assert counts['House']+counts['Cabin']==92 and counts['Hangar']==20
assert counts['Pine']+counts['Fir']>=2000
assert len(bpy.data.collections['Spawns'].objects)==28
assert len(bpy.data.collections['Supplies'].objects)==162
assert len(bpy.data.collections['Transport'].objects)==25
assert not bpy.data.libraries
print('BLENDER ISLAND CHECK',sum(counts.values()),'meshes,',counts['Pine']+counts['Fir'],'trees',flush=True)
