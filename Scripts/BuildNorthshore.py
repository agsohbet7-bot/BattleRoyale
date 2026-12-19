"""UE 5.6 Editor. Generate into a clean Content/Northshore, never replace artist edits."""
import math
import sys
from collections import defaultdict
from pathlib import Path
import unreal as u

project=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
sys.path.insert(0,str(project/'Art'))
from northshore import build
from soundscape import effects
from equipment import vehicles
from forms import sub,cross,norm,linear
base='/Game/Northshore'
folder=base+'/Parts'
level=base+'/Maps/NS_Island'
lib=u.get_editor_subsystem(u.EditorAssetSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
editor=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
stamp=project/'Saved'/'Northshore.ready'
stamp.unlink(missing_ok=True)

def require(ok,note):
    if not ok: raise RuntimeError('NORTHSHORE: '+note)

def xyz(point):
    x,y,z=point
    return u.Vector(x*100,-y*100,z*100)

def finish(asset):
    require(lib.save_loaded_asset(asset,False),'save failed '+asset.get_name())
    return asset

def create_material():
    mat=u.AssetToolsHelpers.get_asset_tools().create_asset('M_Field',folder,u.Material,u.MaterialFactoryNew())
    require(mat,'material creation failed')
    ed=u.MaterialEditingLibrary
    node=ed.create_material_expression(mat,u.MaterialExpressionVertexColor,-420,-80)
    require(ed.connect_material_property(node,'',u.MaterialProperty.MP_BASE_COLOR),'vertex color node')
    ed.recompile_material(mat)
    return finish(mat)

def create_part(key,model,mat,solid):
    # Mirroring Y maps Blender's left to Unreal's left, flipping the winding once.
    positions=[]; normals=[]; colors=[]; uv=[]; indices=[]
    for face,c in model.tris():
        a,b,d=[model.verts[i] for i in face]
        x,y,z=norm(cross(sub(b,a),sub(d,a)))
        off=len(positions)
        n=u.Vector(x,-y,z)
        col=u.LinearColor(*linear(c))
        for point in [a,b,d]:
            positions.append(xyz(point))
            normals.append(n)
            colors.append(col)
        uv.extend((u.Vector2D(0,0),u.Vector2D(1,0),u.Vector2D(0,1)))
        indices.append(u.IntVector(off,off+1,off+2))
    data=u.GeometryScriptSimpleMeshBuffers(vertices=positions,triangles=indices,normals=normals,
                                            uv0=uv,vertex_colors=colors)
    dyn=u.DynamicMesh()
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(dyn,data)
    opts=u.GeometryScriptCreateNewStaticMeshAssetOptions(enable_recompute_normals=False,
        enable_recompute_tangents=True,enable_nanite=False,enable_collision=solid,
        collision_mode=u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE if solid else u.CollisionTraceFlag.CTF_USE_DEFAULT)
    asset,outcome=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dyn,folder+'/'+key,opts)
    require(asset,'mesh '+key+' '+str(outcome))
    asset.set_material(0,mat)
    if not key.startswith('Land_') and key not in ('Sea','Roads','Bridge','Chute') and len(indices)>90:
        reductions=[u.StaticMeshReductionSettings(percent_triangles=f,screen_size=s)
                    for f,s in ((1.,1.),(.51,.22),(.23,.056))]
        editor.set_lods(asset,u.StaticMeshReductionOptions(auto_compute_lod_screen_size=False,reduction_settings=reductions))
    return finish(asset)

def place(cls,p,angle=0):
    a=actors.spawn_actor_from_class(cls,xyz(p),u.Rotator(yaw=-math.degrees(angle)))
    require(a,'spawn '+str(cls))
    return a

def run():
    require(not lib.does_asset_exist(level) and not lib.does_asset_exist(folder+'/M_Field'),
            'output exists. Use a clean checkout to preserve manual edits')
    lib.make_directory(base+'/Maps')
    lib.make_directory(folder)
    models,props,events=build()
    mat=create_material()
    tasks=[]
    for wav in effects(project/'Saved'/'NorthshoreAudio'):
        task=u.AssetImportTask()
        task.set_editor_property('filename',str(wav))
        task.set_editor_property('destination_path',folder)
        task.set_editor_property('automated',True)
        task.set_editor_property('save',True)
        tasks.append(task)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    for task in tasks:
        require(task.get_editor_property('imported_object_paths'),'sound import')
    solid={p.key for p in props}-{'Sea','Roads'}
    assets={}
    for key,model in models.items():
        assets[key]=create_part(key,model,mat,key in solid)
    require(levels.new_level(level),'create '+level)
    clusters=defaultdict(list)
    for key,x,y,z,yaw,scale in props:
        if key in ('Pine','Fir','Rock','House','Cabin','Rust','Blue','Lamp','Hangar','Rye'):
            clusters[key].append(u.Transform(location=xyz((x,y,z)),rotation=u.Rotator(yaw=-math.degrees(yaw)),
                                              scale=u.Vector(scale,scale,scale)))
            continue
        a=place(u.StaticMeshActor,(x,y,z),yaw)
        a.set_actor_label('NS_'+key)
        comp=a.static_mesh_component
        comp.set_static_mesh(assets[key])
        comp.set_collision_profile_name('BlockAll' if key in solid else 'NoCollision')
        if key in ('Sea','Roads'): comp.set_cast_shadow(False)
    cluster_type=u.load_class(None,'/Script/BattleRoyale.BRCluster')
    item_type=u.load_class(None,'/Script/BattleRoyale.BRFieldItem')
    require(cluster_type and item_type,'rebuild BattleRoyaleEditor')
    for key,data in clusters.items():
        a=place(cluster_type,(0,0,0))
        a.set_actor_label('Cluster_'+key)
        comp=a.get_component_by_class(u.HierarchicalInstancedStaticMeshComponent)
        comp.set_static_mesh(assets[key])
        comp.set_collision_profile_name('BlockAll')
        comp.add_instances(data,False,True,False)
        if key in ('Pine','Fir','Rock'): comp.set_cull_distances(52000,67000)
        else: comp.set_cull_distances(105000,128000)
        require(comp.get_instance_count()==len(data),key+' instance count')
    for key,x,y,z,yaw,scale in events:
        if key=='Start':
            place(u.PlayerStart,(x,y,z+1.21),yaw)
        else:
            kind=int(key[-1]) if key.startswith('Loot') else 3+vehicles.index(key)
            item=place(item_type,(x,y,z+.016),yaw)
            item.set_editor_property('kind',kind)
            item.get_component_by_class(u.StaticMeshComponent).set_static_mesh(assets[(['Medkit','Ammo','Energy']+vehicles)[kind]])
            item.set_actor_label('NS_'+key)
    daylight=actors.spawn_actor_from_class(u.DirectionalLight,xyz((0,0,900)),u.Rotator(pitch=-43,yaw=-26))
    sun=daylight.get_component_by_class(u.DirectionalLightComponent)
    sun.set_mobility(u.ComponentMobility.MOVABLE)
    sun.set_intensity(7.2)
    sun.set_editor_property('atmosphere_sun_light',True)
    place(u.SkyAtmosphere,(0,0,0))
    sky=place(u.SkyLight,(0,0,20)).get_component_by_class(u.SkyLightComponent)
    sky.set_mobility(u.ComponentMobility.MOVABLE)
    sky.set_intensity(1.8)
    place(u.ExponentialHeightFog,(0,0,11))
    require(levels.save_current_level() and lib.does_asset_exist(level),'save map')
    stamp.parent.mkdir(exist_ok=True)
    stamp.write_text('%s\n%d parts, %d placements, %d gameplay markers\n'%(level,len(assets),len(props),len(events)))
    u.log('NORTHSHORE READY '+stamp.read_text())

if __name__=='__main__':
    run()
