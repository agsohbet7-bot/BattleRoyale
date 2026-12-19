"""Build a world-scale .blend and render the terrain and harbour from actual game geometry."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import showroom as S
from northshore import build, height
from equipment import vehicles
from math import radians,pi
from mathutils import Vector
import bpy
world=S.sc
world.name='02   •   NORTHSHORE / 4 km'
world.world.node_tree.nodes['Background'].inputs[1].default_value=.67
S.collection=S.group('Northshore')
models,props,events=build()
used={p.key for p in props}|set(vehicles)|{'Medkit','Ammo','Energy'}
for k in used: S.mesh(k,models[k])
regions={n:S.group(n) for n in ['Relief','Woodland','Harbour','Architecture','Transport','Supplies','Spawns']}
for k,x,y,z,yaw,sz in props+events:
    if k=='Start':
        a=bpy.data.objects.new('PlayerStart',None)
        regions['Spawns'].objects.link(a)
        a.location=x,y,z+1
        a.rotation_euler.z=yaw
        continue
    if k.startswith('Loot'): k=['Medkit','Ammo','Energy'][int(k[-1])]
    region='Relief' if k.startswith('Land') or k in ('Sea','Roads','Bridge') else 'Woodland' if k in ('Pine','Fir','Rock') else 'Supplies' if k in ('Medkit','Ammo','Energy') else 'Transport' if k in vehicles else 'Harbour' if y<-1090 else 'Architecture'
    S.obj(k,(x,y,z),yaw,sz,regions[region])
# Relief in the sea surface for the close-up art render.
water=S.material('257189').node_tree
n=water.nodes
lk=water.links
tex=n.new('ShaderNodeTexNoise')
tex.inputs['Scale'].default_value=.38
tex.inputs['Detail'].default_value=3
bump=n.new('ShaderNodeBump')
bump.inputs['Strength'].default_value=.47
bump.inputs['Distance'].default_value=.184
lk.new(n.new('ShaderNodeTexCoord').outputs['Object'],tex.inputs['Vector'])
lk.new(tex.outputs['Fac'],bump.inputs['Height'])
lk.new(bump.outputs[0],n['Principled BSDF'].inputs['Normal'])
sun=bpy.data.lights.new('Sun','SUN')
sun.energy=4.45
sun.angle=.072
sun.color=(1,.864,.674)
lamp=bpy.data.objects.new('Sun',sun)
S.collection.objects.link(lamp)
lamp.rotation_euler=Vector((.57,-.48,1)).to_track_quat('Z','Y').to_euler()
world.cycles.max_bounces=2
world.cycles.samples=4 if S.quick else 24
world.render.resolution_x=1920
world.render.resolution_y=1450
for a in bpy.context.screen.areas:
    if a.type=='VIEW_3D':
        sp=a.spaces.active
        sp.clip_end=30000
        sp.clip_start=.1
        sp.region_3d.view_distance=3955
        sp.shading.color_type='MATERIAL'
        sp.overlay.show_floor=False
if '--tour' not in sys.argv:
    S.frame('Atlas',(940,-3372,5020),(0,30,0),5140)
    S.output('Northshore-Island',save=True)
    world.render.resolution_x=2060
    world.render.resolution_y=1156
    S.frame('Harbour',(-190,-1520,76),(-13,-1307,10),39,False)
    S.output('Northshore-Harbour')
