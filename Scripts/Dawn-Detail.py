"""Stage reviewed Blender art only in the disposable Dawn project after the surface pass."""
from pathlib import Path
import hashlib
import json
import runpy
import unreal as u

root = Path(__file__).resolve().parents[1]
assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve() == (root/"Saved/Dawn14").resolve()
stage = globals().get("stage","study")
art = {"study":"DawnArt","family":"DawnFamily","full":"DawnFinal"}[stage]
data = (root/"Saved"/art/"Details.json").read_bytes()
details = json.loads(data)
assert {"V02","S01","Crate","CargoA"} <= details.keys()
assert all("normals" in mesh and "uv" in mesh for mesh in details.values())
revision = hashlib.sha256(data).hexdigest()[:12]
final = stage == "full"
folder = "/Game/Dawn/Kit" if final else "/Game/Dawn/Detail_"+revision
assert len(details)=={"study":4,"family":8,"full":46}[stage]
if final:
    assert not u.EditorAssetLibrary.does_asset_exist(folder+"/DA_Dawn"), "Preserve existing art revision"
    for script in ("Import-Dock07.py","Dawn-Surface.py"):
        runpy.run_path(str(root/"Scripts"/script),run_name="dawn_operator")
result = runpy.run_path(str(root/"Scripts/Import-Shift.py"),run_name="dawn_preview",
                        init_globals={"detail_folder":folder,"details":details})
models = result["models"]
assets = u.EditorAssetLibrary
catalog = assets.load_asset("/Game/Shift/DA_Shift")
if final:
    catalog = assets.duplicate_loaded_asset(catalog,folder+"/DA_Dawn")
    assert catalog
    catalog.set_editor_property("gloves",assets.load_asset("/Game/Dawn/Operator/SM_Dock07Gloves"))
items = list(catalog.get_editor_property("items"))
props = set(models)
assert len(items) == 24
for row in items:
    code = str(row.get_editor_property("code"))
    if code in models:
        props.remove(code)
        row.set_editor_property("model",models[code])
catalog.set_editor_property("items",items)
assert assets.save_loaded_asset(catalog,False)

maps = u.EditorLoadingAndSavingUtils
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
for level in ("/Game/Maps/ShiftWarehouse01","/Game/Maps/ShiftDuelMenu"):
    world = maps.load_map(level)
    replaced = set()
    all_actors = actors.get_all_level_actors()
    starts = sorted(str(a.get_editor_property("player_start_tag")) for a in all_actors if isinstance(a,u.PlayerStart))
    proxies = [a for a in all_actors if a.get_actor_label().startswith("Proxy_")]
    assert starts==["A","A","B","B"] and len(proxies)==60, (starts,len(proxies))
    count = 0
    for actor in all_actors:
        if not isinstance(actor,u.StaticMeshActor) or not actor.get_actor_label().startswith("Shift_"):
            continue
        component = actor.static_mesh_component
        mesh = component.get_editor_property("static_mesh")
        code = mesh.get_name().removeprefix("SM_")
        if code in props:
            component.set_static_mesh(models[code])
            assert component.get_editor_property("static_mesh") == models[code]
            replaced.add(code)
            count += 1
    # Beacons are spawned from C++ in practice, not stored on either map.
    assert replaced == props - {"Beacon"}, (level, replaced)
    if final:
        assert count==196, count
        level = level.replace("/Shift","/Dawn")
    assert maps.save_map(world,level)
    u.log(f"DAWN {level} {count} visuals 60 proxies 4 starts")
u.log(f"DAWN staged {len(models)} detail models in {folder}")
