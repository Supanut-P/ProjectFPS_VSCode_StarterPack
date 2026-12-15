"""Assemble the approved local Shift exports in a clean Blender Lab session."""
from pathlib import Path
from datetime import datetime
import json
import bpy
from mathutils import Vector

assert bpy.app.background and not bpy.data.filepath
assert set(bpy.data.objects.keys()) == {"Camera", "Cube", "Light", "MCP_Test"}
folder = Path(__file__).resolve().parents[1] / "Saved" / "Shift"
index = json.loads((folder / "index.json").read_text(encoding="utf-8"))
assert len(index) == 46
expected = {entry["id"] for entry in index}
assert len(expected) == 46
seen = set()
output = {}
for group, count in [("Arena", 200), ("Catalog", 24)]:
    path = folder / f"Shift-{group}.glb"
    assert path.is_file() and path.resolve().parent == folder
    scene = bpy.data.scenes.new("Shift " + group)
    bpy.context.window.scene = scene
    scene.unit_settings.system = "METRIC"
    assert bpy.ops.import_scene.gltf(filepath=str(path)) == {"FINISHED"}
    objects = [ob for ob in scene.objects if ob.type == "MESH"]
    assert len(objects) == count, (group, len(objects))
    for ob in objects:
        code = ob.name.split(".")[0]
        assert code in expected, ob.name
        assert ob.data.polygons and ob.data.materials, ob.name
        seen.add(code)
        if code not in output:
            mesh = ob.data
            mesh.calc_loop_triangles()
            # Convert local meters to Unreal centimeters and reflect Y once.
            points = [[round(100*v.co.x, 5), round(-100*v.co.y, 5), round(100*v.co.z, 5)]
                      for v in mesh.vertices]
            mats = [m.name.split(".")[0] for m in mesh.materials]
            triangles = [[*t.vertices, mats[t.material_index]] for t in mesh.loop_triangles]
            original = next(row for row in index if row["id"] == code)
            assert len(triangles) == original["triangles"], code
            for axis, bounds in enumerate(original["bounds"]):
                values = [p[axis] for p in points]
                assert abs(max(values)-min(values)-bounds[1]+bounds[0]) < .01, (code, axis)
            output[code] = dict(points=points, triangles=triangles)
    for mesh in {ob.data for ob in objects}:
        assert not mesh.validate(verbose=True), mesh.name
assert seen == expected
(folder / "BlenderMeshes.json").write_text(json.dumps(output, separators=(",", ":")), encoding="utf-8")
scene.render.engine = 'CYCLES'
scene.cycles.samples = 5
scene.cycles.use_denoising = True
scene.render.resolution_percentage = 100
scene.render.resolution_x, scene.render.resolution_y = 820, 480
scene.world = bpy.data.worlds.new("Shift Studio")
scene.world.color = (.065, .075, .095)
center = bpy.data.objects["V03"].location.copy()
for ob in objects:
    ob.hide_render = ob.name != "V03"
for delta, energy in [((-.4, -.6, .8), 14), ((.6, .3, .5), 24), ((0, -.4, -.4), 4)]:
    bpy.ops.object.light_add(type='AREA', location=center+Vector(delta))
    ob = bpy.context.object
    ob.data.energy, ob.data.size = energy, .55
    ob.rotation_euler = (center-ob.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add()
camera = scene.camera = bpy.context.object
camera.data.type = 'ORTHO'
for name, delta, width in [('Side',(0,-1,0),.69), ('Front',(1,-.45,.27),.48),
                           ('Rear',(-1,-.4,.28),.46), ('Detail',(-.22,-1,.25),.32)]:
    camera.location = center + Vector(delta)
    camera.rotation_euler = (center-camera.location).to_track_quat('-Z','Y').to_euler()
    camera.data.ortho_scale = width
    scene.render.filepath = str(folder / ('Blender'+name+'.png'))
    bpy.ops.render.render(write_still=True)
for ob in objects:
    ob.hide_render = False
bpy.context.window.scene = bpy.data.scenes["Shift Arena"]
target = folder / datetime.now().strftime("Shift-%Y%m%d-%H%M%S-%f.blend")
assert not target.exists()
assert bpy.ops.wm.save_as_mainfile(filepath=str(target)) == {"FINISHED"}
