"""Export the mobile meshes and eight rigidly weighted character variants from the studio."""
from pathlib import Path
import bpy,sys
from mathutils import Matrix
sys.path.insert(0,str(Path(__file__).resolve().parent))
from equipment import gear,suits
from settlements import scenery
from operators import prefix
from soundscape import effects
out=Path(sys.argv[-1]).resolve()
fbx=out/'FBX'
fbx.mkdir(exist_ok=True)
effects(out/'WAV')

def export(name,objects,animated=False):
    bpy.ops.object.select_all(action='DESELECT')
    for a in objects: a.select_set(True)
    bpy.context.view_layer.objects.active=objects[0]
    path=fbx/(name+'.fbx')
    res=bpy.ops.export_scene.fbx(filepath=str(path),use_selection=True,add_leaf_bones=False,
        axis_forward='-Y',axis_up='Z',apply_unit_scale=True,bake_anim=animated,
        bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,bake_anim_simplify_factor=0)
    assert 'FINISHED' in res and path.stat().st_size>1000

for scene,keys in [('Island',list(scenery())),('Models',list(gear()))]:
    bpy.ops.wm.open_mainfile(filepath=str(out/('Northshore-'+scene+'.blend')))
    for key in keys:
        inst=bpy.data.objects.new('SM_'+key,bpy.data.meshes[key])
        bpy.context.scene.collection.objects.link(inst)
        export('SM_'+key,[inst])
        bpy.data.objects.remove(inst,do_unlink=True)

rigs=list(bpy.data.collections['04 • All variants'].objects)
for k in range(4):
    for female in (False,True):
        tag=prefix(female,k)
        rig=next(x for x in rigs if x.type=='ARMATURE' and x.name.startswith(tag))
        rig.matrix_world=Matrix.Identity(4)
        bpy.context.view_layer.update()
        parts=[]
        for o in list(rig.children):
            if o.parent_bone=='Weapon': continue
            data=o.data.copy()
            data.transform(o.matrix_world)
            model=bpy.data.objects.new('SK_'+tag+o.parent_bone,data)
            bpy.context.scene.collection.objects.link(model)
            model.vertex_groups.new(name=o.parent_bone).add(list(range(len(data.vertices))),1.,'REPLACE')
            mod=model.modifiers.new('Motion','ARMATURE')
            mod.object=rig
            model.parent=rig
            parts.append(model)
        rig.animation_data_create()
        rig.animation_data.action=next(a for a in bpy.data.actions if a.name.startswith(tag+'stride'))
        bpy.context.scene.frame_set(1)
        export('SK_'+tag.rstrip('_'),[rig]+parts,True)
        rig.animation_data.action=None
bpy.ops.wm.read_factory_settings(use_empty=True)
for asset in ['SK_M_Forest','SK_F_Winter','SM_Sedan','SM_AKM','SM_House']:
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete()
    bpy.ops.import_scene.fbx(filepath=str(fbx/(asset+'.fbx')),use_anim=True)
    objs=list(bpy.context.scene.objects)
    assert any(o.type=='MESH' and len(o.data.vertices)>8 for o in objs)
    if asset.startswith('SK'):
        assert any(o.type=='ARMATURE' and o.animation_data and o.animation_data.action for o in objs)
        assert sum(o.type=='MESH' and len(o.vertex_groups)>0 for o in objs)>=1
    print('ROUND-TRIP',asset,len(objs))
