"""Dawn lights and floor visibility. Runs exclusively in the isolated game copy."""
from pathlib import Path
import unreal as u

root = Path(__file__).resolve().parents[1]
lab = root / "Saved/Dawn14"
assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve() == lab.resolve()
maps = u.EditorLoadingAndSavingUtils
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
level = "/Game/Maps/ShiftWarehouse01"
world = maps.load_map(level)
assert world and world.get_name() == "ShiftWarehouse01"
cube = u.load_asset("/Engine/BasicShapes/Cube")


def add(cls, xyz, pitch=0, yaw=0):
    obj = actors.spawn_actor_from_class(cls, u.Vector(*xyz), u.Rotator(roll=0,pitch=pitch,yaw=yaw))
    obj.set_actor_label("Dawn_" + obj.get_name())
    return obj


def shade(x,z,width,height):
    # Shadow-only geometry cuts a band of clerestory windows into the opaque wall.
    obj = add(u.StaticMeshActor,(x,-1465,z))
    c = obj.static_mesh_component
    c.set_static_mesh(cube)
    c.set_collision_profile_name("NoCollision")
    c.set_hidden_in_game(True)
    c.set_cast_hidden_shadow(True)
    obj.set_actor_scale3d(u.Vector(width/100,.12,height/100))


all_actors = list(actors.get_all_level_actors())
assert not any(a.get_actor_label().startswith("Dawn_") for a in all_actors), "Use a clean 1.3 map"
floor_count = 0
for a in all_actors:
    if isinstance(a,u.StaticMeshActor):
        comp = a.static_mesh_component
        asset = comp.get_editor_property("static_mesh")
        if asset and asset.get_name() == "SM_Floor":
            # Keep the tile visible when the foreground model drops between frames.
            comp.set_editor_property("bounds_scale", 1.6)
            floor_count += 1
        if asset and asset.get_name() in ("SM_Wall","SM_Frost") and a.get_actor_location().y < -1300:
            comp.set_cast_shadow(False)
    if isinstance(a,u.RectLight):
        c = a.get_component_by_class(u.RectLightComponent)
        middle = abs(a.get_actor_location().y) < 20
        c.set_intensity(37 if middle else 28)
        c.set_light_color(u.LinearColor(.65,.8,1,1) if middle else u.LinearColor(1,.84,.65,1))
    if isinstance(a,u.PointLight):
        c = a.get_component_by_class(u.PointLightComponent)
        c.set_intensity(9)
        c.set_light_color(u.LinearColor(.78,.86,1,1))

assert floor_count == 77, floor_count
shade(0,281,4600,630)
shade(0,909,4600,263)
shade(0,686,4600,7)
for x in range(-2100,2101,600):
    shade(x,688,64,190)
    if x<2100:
        for i in (150,300,450):
            shade(x+i,688,6,190)
sun = add(u.DirectionalLight,(0,0,900),-31,66)
sunlight = sun.get_component_by_class(u.DirectionalLightComponent)
sunlight.set_mobility(u.ComponentMobility.MOVABLE)
sunlight.set_intensity(3.6)
sunlight.set_light_color(u.LinearColor(1,.815,.587,1))
sunlight.set_cast_shadows(True)
sunlight.set_editor_property("light_source_angle",1.4)
sunlight.set_editor_property("dynamic_shadow_distance_movable_light",5100)
for x in (-1520,-610,610,1520):
    bounce = add(u.PointLight,(x,-990,462))
    c = bounce.get_component_by_class(u.PointLightComponent)
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_light_color(u.LinearColor(.64,.8,1,1))
    c.set_cast_shadows(False)
    c.set_editor_property("attenuation_radius",1260)
    c.set_intensity(17)
assert maps.save_map(world,level)
# The scene capture in the menu already has three studio lamps.
sunlight.set_intensity(.12)
assert maps.save_map(world,"/Game/Maps/ShiftDuelMenu")
print("DAWN saved lighting in",lab)
