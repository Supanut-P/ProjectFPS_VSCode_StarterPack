"""Export the local Unreal reference only into the ignored staging directory."""
from pathlib import Path
import unreal as ue

mesh = ue.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple')
task = ue.AssetExportTask()
task.object = mesh
task.automated = True
task.prompt = False
task.replace_identical = True
task.filename = str(Path(ue.Paths.project_saved_dir()).resolve() / "BlendLab" / "Rig.fbx")
task.options = ue.FbxExportOption()
task.options.level_of_detail = False
task.options.collision = False
assert ue.Exporter.run_asset_export_task(task), task.errors
print("DOCK07 exported", task.filename)
