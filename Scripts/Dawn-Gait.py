"""Build a directional UE blend space in the Dawn staging project."""
from pathlib import Path
import unreal as u

lab = Path(__file__).resolve().parents[1] / "Saved/Dawn14"
assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve() == lab.resolve()
assets = u.EditorAssetLibrary
root = "/Game/Characters/Mannequins/Anims/Rifle"
body = assets.load_asset("/Game/Characters/Dock07/SKM_Dock07")
skeleton = body.get_editor_property("skeleton")
factory = u.BlendSpaceFactoryNew()
factory.set_editor_property("target_skeleton", skeleton)
factory.set_editor_property("preview_skeletal_mesh", body)
folder = "/Game/Dawn/Animation"
name = "BS_DockMotion"
assert not assets.does_asset_exist(folder+"/"+name)
space = u.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,u.BlendSpace,factory)
assert space
axes = []
for axis in ("Forward","Right"):
    p = u.BlendParameter()
    for key,value in (("display_name",axis),("min",-1.),("max",1.),("grid_num",4)):
        p.set_editor_property(key,value)
    axes.append(p)

samples = []
def sample(path, x, y):
    clip = assets.load_asset(root+"/"+path)
    assert clip and clip.get_editor_property("skeleton") == skeleton, path
    entry = u.BlendSample()
    entry.set_editor_property("animation",clip)
    entry.set_editor_property("sample_value",u.Vector(x,y,0))
    samples.append(entry)

sample("MF_Rifle_Idle_ADS",0,0)
for gait, radius in (("Walk",.5),("Jog",1.)):
    for x, forward in enumerate(("Bwd","","Fwd"),start=-1):
        for y, side in enumerate(("Left","","Right"),start=-1):
            if not x and not y:
                continue
            key = "_".join(filter(None,[forward,side]))
            sample(f"{gait}/MF_Rifle_{gait}_{key}",x*radius,y*radius)
count = u.BlendSpaceScriptingLibrary.setup(space,axes,samples)
assert count == 17, count
assert assets.save_loaded_asset(space,False)
u.log("GAIT validated 17 samples with matching skeleton")
