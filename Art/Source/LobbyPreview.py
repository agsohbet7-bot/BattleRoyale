"""Preview one operator without altering the editable collection or the multiplayer scene."""
import bpy, math
from mathutils import Vector
scene=bpy.context.scene
for o in scene.objects:
    base=o
    while base.parent:base=base.parent
    if base.name.startswith("Kadro ") and base.name!="Kadro 0":
        o.hide_render=True
hero=bpy.data.objects['Kadro 0']
hero.location=(1.4,-.08,0)
hero.rotation_euler.z=.34
cam=scene.camera
cam.location=(6.1,.64,1.08)
cam.rotation_euler=(Vector((1.4,-.08,1.00))-cam.location).to_track_quat('-Z','Y').to_euler()
cam.data.lens=34
cam.data.dof.use_dof=True
cam.data.dof.focus_distance=4.68
cam.data.dof.aperture_fstop=1.25
scene.render.resolution_x=1600
scene.render.resolution_y=800
scene.render.image_settings.file_format='PNG'
scene.cycles.samples=64
