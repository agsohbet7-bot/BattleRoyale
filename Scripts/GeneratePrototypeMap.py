import unreal
# Run inside Unreal Editor with Python Editor Script Plugin enabled.
# Prototype geometry only; not production terrain or art.
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level.new_level("/Game/Maps/NorthshorePrototype")
cube = unreal.load_asset("/Engine/BasicShapes/Cube")
def block(name, x, y, z, sx, sy, sz):
    a = actors.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(x,y,z))
    a.set_actor_label(name)
    a.static_mesh_component.set_static_mesh(cube)
    a.set_actor_scale3d(unreal.Vector(sx,sy,sz))
    return a
block("Prototype ground 4km",0,0,-100,4000,4000,2)
for i in range(12):
    x = (i % 4) * 1800 - 2700
    y = (i // 4) * 2200 - 2200
    block("Building block %02d" % i,x,y,200,8,10,4)
actors.spawn_actor_from_class(unreal.PlayerStart,unreal.Vector(0,0,150))
actors.spawn_actor_from_class(unreal.DirectionalLight,unreal.Vector(0,0,1000),unreal.Rotator(-45,30,0))
actors.spawn_actor_from_class(unreal.SkyLight,unreal.Vector(0,0,1000))
level.save_current_level()
