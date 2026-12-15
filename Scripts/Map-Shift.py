"""Build independent Shift maps in UE 5.9, retaining the warehouse gameplay collision."""
from pathlib import Path
import json
import unreal as u

root = Path(__file__).resolve().parents[1]
layout = json.loads((root/"Saved/Shift/Arena.json").read_text())
assets = u.EditorAssetLibrary
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
maps = u.EditorLoadingAndSavingUtils
models = {row["id"]:assets.load_asset("/Game/Shift/SM_"+row["id"]) for row in layout}
assert len(models) == 22 and all(models.values())
world = maps.load_map("/Game/Maps/Warehouse01")
assert world and editor.get_editor_world().get_name() == "Warehouse01"
# Save As first. The artist's original package is never saved or modified.
arena = "/Game/Maps/ShiftWarehouse01"
menu = "/Game/Maps/ShiftDuelMenu"
assert maps.save_map(world, arena)
world = maps.load_map(arena)
assert world.get_name() == "ShiftWarehouse01", world.get_name()
decor = []
solids = 0
starts = []
# Exact solid dimensions from Warehouse01 in cm. The old BasicShapes profile
# can report collision on decorative ribs as well, so match the intended solids.
dimensions = {(4200,2900,40), (4220,2920,30), (36,2900,970), (4200,32,970),
              (4200,25,250), (74,48,435), (74,847,35), (40,66,960), (525,220,250),
              (142,142,134), (61,61,92), (1000,246,156), (432,244,20), (315,69,172)}
for actor in actors.get_all_level_actors():
    if isinstance(actor, u.PlayerStart):
        starts.append(str(actor.get_editor_property("player_start_tag")))
    if isinstance(actor, u.StaticMeshActor):
        comp = actor.static_mesh_component
        size = actor.get_actor_scale3d()
        if tuple(round(v*100) for v in (size.x,size.y,size.z)) not in dimensions:
            decor.append(actor)
        else:
            # Retain both boxes and cylinders intact for movement and visibility queries.
            comp.set_visibility(False)
            comp.set_hidden_in_game(True)
            comp.set_cast_shadow(False)
            actor.set_actor_label("Proxy_" + actor.get_actor_label())
            solids += 1
assert sorted(starts) == ["A","A","B","B"]
assert solids == 60 and len(decor) > 100, (solids,len(decor))
assert actors.destroy_actors(decor)
count = 0
for row in layout:
    code = row["id"]
    if code == "Beacon":
        continue  # Host creates and hides these at runtime.
    pos = u.Vector(row["x"], -row["y"], row["z"])
    rot = u.Rotator(roll=0, pitch=row["pitch"], yaw=-row["yaw"])
    actor = actors.spawn_actor_from_class(u.StaticMeshActor, pos, rot)
    actor.set_actor_label("Shift_" + code + "_" + str(count))
    comp = actor.static_mesh_component
    comp.set_static_mesh(models[code])
    comp.set_collision_profile_name("NoCollision")
    if code in ("Frost","Light","Floor","Lane"):
        comp.set_cast_shadow(False)
    count += 1
assert count == 196
assert maps.save_map(world,arena)
assert maps.save_map(world,menu)
u.log(f"SHIFT maps {count} art actors {solids} collision proxies {starts}")
