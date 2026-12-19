"""blender --background --factory-startup --python Art/showroom.py -- /output [--preview]"""
import bpy, os, sys, math, json
from pathlib import Path
from mathutils import Vector, Matrix
sys.path.insert(0,str(Path(__file__).resolve().parent))
from equipment import *
from operators import operators,grip,prefix

out=Path(sys.argv[sys.argv.index('--')+1]).resolve()
out.mkdir(parents=True,exist_ok=True)
quick='--preview' in sys.argv
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
sc.name='01   •   NORTHSHORE'
sc.render.engine='CYCLES'
sc.cycles.samples=5 if quick else 48
sc.cycles.max_bounces=4
sc.cycles.use_denoising=False
sc.render.resolution_percentage=62 if quick else 100
sc.render.resolution_x=2000
sc.render.resolution_y=1220
sc.render.film_transparent=False
sc.view_settings.view_transform='AgX'
sc.view_settings.look='AgX - Medium High Contrast'
sc.world=bpy.data.worlds.new('Cool daylight')
sc.world.use_nodes=True
sc.world.node_tree.nodes['Background'].inputs[0].default_value=(.31,.45,.62,1)
sc.world.node_tree.nodes['Background'].inputs[1].default_value=.42
sc.render.fps=24
sc.frame_end=24
mats={}
def material(c):
    if c in mats: return mats[c]
    a=mats[c]=bpy.data.materials.new('NS_'+c)
    a.diffuse_color=linear(c)
    a.use_nodes=True
    bs=a.node_tree.nodes['Principled BSDF']
    bs.inputs['Base Color'].default_value=linear(c)
    if c in (steel,alloy,ink):
        bs.inputs['Metallic'].default_value=.62
        bs.inputs['Roughness'].default_value=.34
    elif c in (glass,'bd671c','197f90','257189','277e8d'):
        bs.inputs['Metallic'].default_value=.58
        bs.inputs['Roughness'].default_value=.18
    elif c in (ivory,gold):
        bs.inputs['Emission Color'].default_value=linear(c)
        bs.inputs['Emission Strength'].default_value=.21
    else: bs.inputs['Roughness'].default_value=.73
    return a
models={}
def mesh(key,m):
    data=bpy.data.meshes.new(key)
    data.from_pydata(m.verts,[],[p for p,c in m.polys])
    data.update()
    indices={}
    for p,c in m.polys:
        if c not in indices:
            indices[c]=len(indices)
            data.materials.append(material(c))
    data.polygons.foreach_set('material_index',[indices[c] for p,c in m.polys])
    if data.validate(verbose=True): raise ValueError(key)
    models[key]=data

def group(title):
    col=bpy.data.collections.new(title)
    sc.collection.children.link(col)
    return col

def obj(key,pos=(0,0,0),yaw=0,sz=1,col=None):
    o=bpy.data.objects.new(key,models[key])
    (col or collection).objects.link(o)
    o.location=pos
    o.rotation_euler.z=yaw
    o.scale=(sz,)*3
    return o

def frame(name,pos,target,span,ortho=True):
    c=bpy.data.cameras.new(name)
    o=bpy.data.objects.new(name,c)
    collection.objects.link(o)
    sc.camera=o
    o.location=pos
    o.rotation_euler=(Vector(target)-Vector(pos)).to_track_quat('-Z','Y').to_euler()
    c.type='ORTHO' if ortho else 'PERSP'
    if ortho: c.ortho_scale=span
    else: c.lens=span
    c.clip_end=25000
    c.clip_start=.025
    return o

def light(pos,watts,color,radius,tar=(0,0,.5)):
    l=bpy.data.lights.new('Softbox','AREA')
    l.energy=watts
    l.color=color
    l.shape='DISK'
    l.size=radius
    o=bpy.data.objects.new(l.name,l)
    collection.objects.link(o)
    o.location=pos
    o.rotation_euler=(Vector(tar)-Vector(pos)).to_track_quat('-Z','Y').to_euler()

def studio(x=1):
    m=Mesh()
    m.box((0,0,-.143),(120,120,.27),'424f54')
    mesh('Base'+str(x),m)
    obj('Base'+str(x))
    light((4*x,-3*x,6*x),880*x*x,(1,.84,.66),3.3*x)
    light((2*x,5*x,3*x),420*x*x,(.65,.82,1),3*x)
    light((-3*x,3*x,4*x),1440*x*x,(1,.802,.539),3.9*x)
    light((-4*x,-4*x,3*x),970*x*x,(.467,.741,1),2.7*x)

def person(f,k,weapon_id,p,yaw=0):
    name=prefix(f,k)
    arm=bpy.data.armatures.new(name+'Rig')
    rig=bpy.data.objects.new(name+'Rig',arm)
    collection.objects.link(rig)
    bpy.context.view_layer.objects.active=rig
    rig.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    def bone(label,start,end,parent=None):
        q=arm.edit_bones.new(label)
        q.head=start
        q.tail=end
        if parent: q.parent=arm.edit_bones[parent]
    bone('Root',(0,0,0),(0,0,.5))
    bone('Body',(0,0,.899),(0,0,1.47),'Root')
    bone('Weapon',grip,add(grip,(.5,0,0)),'Body')
    for code,s in [('L',1),('R',-1)]:
        bone('Thigh'+code,(0,.111*s,.899),(.02,.111*s,.491),'Root')
        bone('Shin'+code,(.02,.111*s,.491),(-.03,.111*s,.094),'Thigh'+code)
    bpy.ops.object.mode_set(mode='OBJECT')
    rig.select_set(False)
    for segment in ('Body','ThighL','ThighR','ShinL','ShinR','Weapon'):
        o=obj(name+segment) if segment!='Weapon' else obj(weapons[weapon_id],grip)
        o.parent=rig
        o.parent_type='BONE'
        o.parent_bone=segment
        o.matrix_parent_inverse=(rig.pose.bones[segment].matrix @ Matrix.Translation((0,arm.bones[segment].length,0))).inverted()
    rig.location=p
    rig.rotation_euler.z=yaw
    poses=rig.pose.bones
    for a in range(1,26,3):
        phase=(a-1)/24*2*pi
        for s,code in [(1,'R'),(-1,'L')]:
            # Local Z approximates the sagittal hinge for a descending bone.
            for key,angle in [('Thigh',s*26*sin(phase)+5),('Shin',-7-39*max(0,s*cos(phase)))]:
                joint=poses[key+code]
                joint.rotation_mode='QUATERNION'
                rot=arm.bones[key+code].matrix_local.to_3x3()
                joint.rotation_quaternion=(rot.inverted() @ Matrix.Rotation(radians(-angle),3,'Y') @ rot).to_quaternion()
                joint.keyframe_insert('rotation_quaternion',frame=a)
        poses['Root'].location=(0,.021*(1-cos(2*phase)),0)
        poses['Root'].keyframe_insert('location',frame=a)
    rig.animation_data.action.name=name+'stride'
    rig.animation_data.action.use_fake_user=True
    rig.animation_data.action=None
    for pb in rig.pose.bones: pb.matrix_basis.identity()
    return rig

def output(title,save=False):
    sc.frame_set(1)
    if save and not quick:
        bpy.ops.wm.save_as_mainfile(filepath=str(out/(title+'.blend')),compress=True)
    sc.render.filepath=str(out/(title+'.png'))
    bpy.ops.render.render(write_still=True)

if __name__=='__main__':
    definitions={**gear(),**operators()}
    for k,m in definitions.items(): mesh(k,m)
    collection=group('01 • Patrol')
    studio()
    person(False,1,0,(0,-1.48,0),.64)
    person(True,0,1,(0,-.471,0),.49)
    person(False,2,4,(0,.552,0),.54)
    person(True,3,2,(0,1.535,0),3.25)
    frame('Patrol',(7,-.51,2.53),(0,0,1.02),4.06)
    output('Northshore-Patrol')
    collection.hide_render=True
    collection.hide_viewport=True
    collection=group('02 • Transport')
    studio(2.5)
    obj('Offroad',(-2.95,-1.42,.013),.43)
    obj('Sedan',(.048,3.306,.01),.395)
    obj('Motorcycle',(.181,-3.733,.01),.659)
    obj('Boat',(2.695,.319,.358),.9,1)
    frame('Transport',(11,-7,10),(0,0,.79),11.67)
    output('Northshore-Transport')
    collection.hide_render=True
    collection.hide_viewport=True
    collection=group('03 • Equipment')
    studio(.85)
    for i,idx in enumerate([4,3,1,0,2,5]):
        w=obj(weapons[idx],(-.392,.97-i*.39,.088),0)
        w.rotation_euler.x=-pi/2
    for i,item in enumerate(['Ammo','Medkit','Energy']):
        obj(item,(.87,.66-i*.661,.002),.1)
    frame('Equipment',(.145,-.801,5),(.105,.01,0),2.74)
    sc.render.resolution_x=sc.render.resolution_y=1590
    output('Northshore-Equipment')
    collection.hide_render=True
    collection.hide_viewport=True
    collection=group('04 • All variants')
    for i in range(8): person(i%2,i//2,i%6,(0,(i-3.5)*1.07,0),.35)
    obj('Chute',(0,0,1))
    for i,key in enumerate(vehicles): obj(key,(-6,(i-1.5)*3,0),0)
    for i,key in enumerate(weapons+['Medkit','Ammo','Energy']): obj(key,(3,(i-4)*.654,.8),0)
    frame('All variants',(15,-6,10),(-1,0,1.8),15)
    studio(3.4)
    if not quick: bpy.ops.wm.save_as_mainfile(filepath=str(out/'Northshore-Models.blend'),compress=True)
