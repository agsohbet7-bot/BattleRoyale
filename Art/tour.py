"""Render a camera study on Northshore. This is a Blender sequence, not UE gameplay."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from island_scene import world,S,models,Vector,bpy,pi
from operators import prefix
from equipment import weapons

S.collection=S.group('Dock • Camera study')
for k in models:
    if k.startswith(('M_','F_')) or k in weapons:
        S.mesh(k,models[k])
S.obj('Offroad',(-109.79,-1364.55,2.876),-1.028)
S.obj('Motorcycle',(-106.4,-1366.52,2.876),-1.121)
S.obj('Sedan',(-114.18,-1365.3,2.876),-2.304)
S.person(False,1,0,(-109.3,-1368.0,2.876),-1.052)
S.person(True,0,1,(-108.038,-1368.152,2.876),-1.145)
# Panoramic sky using the world ray elevation.
nt=world.world.node_tree
coord=nt.nodes.new('ShaderNodeTexCoord')
sep=nt.nodes.new('ShaderNodeSeparateXYZ')
ramp=nt.nodes.new('ShaderNodeValToRGB')
ramp.color_ramp.elements[0].color=(1,.906,.794,1)
ramp.color_ramp.elements[1].color=(.185,.398,.685,1)
ramp.color_ramp.elements[1].position=.405
nt.links.new(coord.outputs['Generated'],sep.inputs[0])
nt.links.new(sep.outputs['Z'],ramp.inputs[0])
nt.links.new(ramp.outputs[0],nt.nodes['Background'].inputs[0])
world.world.node_tree.nodes['Background'].inputs[1].default_value=.956
world.render.resolution_x=960
world.render.resolution_y=540
world.render.use_persistent_data=True
world.render.fps=20
world.render.image_settings.file_format='PNG'
world.cycles.samples=3 if S.quick else 3
world.cycles.max_bounces=1
world.cycles.use_adaptive_sampling=False
shots=[
(42,(-203,-1513,101),(-134,-1461,59),(-16,-1297,13),(-36,-1311,6),37),
(34,(-99.5,-1405,4.9),(-93.5,-1403,2.86),(-97.59,-1397,.863),(-97.59,-1397,.913),36),
(42,(-113.195,-1374.9,6.5),(-104.26,-1374.426,5.713),(-109.57,-1366.88,3.881),(-109.137,-1366.872,3.882),43),
(50,(-110.61,-1372.47,4.8),(-107.39,-1371.696,4.379),(-108.738,-1368.076,3.934),(-108.67,-1368.031,4.051),41)]
first=1
frames=[]
for dt,a,b,c,d,lens in shots:
    camera=S.frame('Cut',a,c,lens,False)
    marker=world.timeline_markers.new(camera.name,frame=first)
    marker.camera=camera
    for i in range(dt):
        t=i/(dt-1)
        camera.location=Vector(a).lerp(Vector(b),t)
        camera.rotation_euler=(Vector(c).lerp(Vector(d),t)-camera.location).to_track_quat('-Z','Y').to_euler()
        camera.keyframe_insert('location',frame=first+i)
        camera.keyframe_insert('rotation_euler',frame=first+i)
    frames.extend([first,first+dt//2,first+dt-1])
    first+=dt
world.frame_start=1
world.frame_end=first-1
world.render.filepath=str(S.out/'take_')
if S.quick:
    for i in frames:
        world.frame_set(i)
        world.render.filepath=str(S.out/('take_%04d.png'%i))
        bpy.ops.render.render(write_still=True)
else:
    world.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(S.out/'Northshore-Cameras.blend'),compress=True)
    bpy.ops.render.render(animation=True)
