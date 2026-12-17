"""Import reviewed Blender meshes using UE 5.9 GeometryScripting. Never modify the base catalog."""
import json
import math
from pathlib import Path
import unreal as u

root = Path(__file__).resolve().parents[1]
src = root / "Saved/Shift"
folder = "/Game/Shift"
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
ml = u.MaterialEditingLibrary
data = json.loads((src/"BlenderMeshes.json").read_text())
assert len(data) == 46
base = assets.load_asset("/Game/Armory/DA_Dock")
items = list(base.get_editor_property("items"))
codes = {str(row.get_editor_property("code")) for row in items}
assert len(codes) == len(items) == 24 and codes <= data.keys()


def prop(obj, **values):
    for key, value in values.items():
        obj.set_editor_property(key, value)
    return obj


def existing(name):
    path = folder + "/" + name
    return assets.load_asset(path) if assets.does_asset_exist(path) else None


def surface():
    name = "M_Shift"
    if existing(name):
        return existing(name)
    mat = tools.create_asset(name, folder, u.Material, u.MaterialFactoryNew())

    def node(kind, x, y, **values):
        return prop(ml.create_material_expression(mat, getattr(u, "MaterialExpression"+kind), x, y), **values)

    def link(a, b, pin, channel=""):
        assert ml.connect_material_expressions(a, channel, b, pin), pin

    def output(a, pin):
        assert ml.connect_material_property(a, "", getattr(u.MaterialProperty, "MP_"+pin))

    vc = node("VertexColor", -1050, -320)
    local = node("LocalPosition", -1250, 60)
    # Broad weathering with a finer layer of grain. Alpha reserves luminous surfaces.
    mottling = node("Noise", -950, 40, levels=2, scale=.055, output_min=.73, output_max=1.09)
    grain = node("Noise", -950, 420, levels=1, scale=1.25, output_min=.85, output_max=1.12)
    link(local, mottling, "")
    link(local, grain, "")
    detail = node("Multiply", -650, 120)
    link(mottling, detail, "A")
    link(grain, detail, "B")
    tint = node("Multiply", -350, -150)
    link(vc, tint, "A")
    link(detail, tint, "B")
    output(tint, "BASE_COLOR")
    rough = node("Multiply", -350, 120, const_b=.69)
    link(mottling, rough, "A")
    output(rough, "ROUGHNESS")
    output(node("Constant", -350, 250, r=.14), "METALLIC")
    lit = node("Multiply", -610, -400)
    link(vc, lit, "A")
    link(vc, lit, "B", "A")
    glow = node("Multiply", -340, -400, const_b=2.1)
    link(lit, glow, "A")
    output(glow, "EMISSIVE_COLOR")
    # The NullRHI import saves the graph. Cook compiles it for the target RHI.
    assert assets.save_loaded_asset(mat)
    return mat


palette = {name: tuple((int(col[i:i+2],16)/255)**2.2 for i in (0,2,4))
           for name, col in json.loads((src/"Palette.json").read_text()).items()}
env = {key: u.LinearColor(*rgb, 1 if key=="frost" else .32 if key=="hot" else .036)
       for key,rgb in palette.items()}
paint = {key: u.LinearColor(max(.032, sum(rgb)/3*1.45), 0, 0, 1) for key,rgb in palette.items()}
paint.update(paint=u.LinearColor(.2,.92,0,1), hot=u.LinearColor(.2,1,.55,1),
             light=u.LinearColor(.32,1,1,1), glass=u.LinearColor(.11,.44,.18,1))
warehouse = None if __name__ == "dawn_preview" else surface()
finish = assets.load_asset("/Game/Armory/M_Forged")


def create(code, mesh):
    name = "SM_" + code
    if existing(name):
        return existing(name)
    positions, normals, colors, triangles, uv = [], [], [], [], []
    colors_by_name = paint if code in codes else env
    points = mesh["points"]
    authored = "uv" in mesh or "normals" in mesh
    if authored:
        assert len(mesh["uv"]) == len(mesh["normals"]) == len(mesh["triangles"]), code
    verts = [u.Vector(*p) for p in points]
    for face,(i,j,k,label) in enumerate(mesh["triangles"]):
        a,b,c = points[i],points[j],points[k]
        x,y,z = (c[d]-a[d] for d in range(3))
        r,s,t = (b[d]-a[d] for d in range(3))
        n = (y*t-z*s, z*r-x*t, x*s-y*r)
        mag = math.hypot(*n)
        assert mag > 1e-8, code
        normal = u.Vector(*(v/mag for v in n))
        q = len(positions)
        triangles.append(u.IntVector(q,q+1,q+2))
        # Keep the 1.3 projection only for the original meshes without corner data.
        axis = max(range(3), key=lambda d:abs(n[d]))
        for corner,idx in enumerate((i,j,k)):
            p = points[idx]
            positions.append(verts[idx])
            colors.append(colors_by_name[label])
            if authored:
                s0,t0 = mesh["uv"][face][corner]
                ns = mesh["normals"][face][corner]
                assert math.isfinite(s0) and math.isfinite(t0), (code,face)
                assert len(ns)==3 and abs(math.hypot(*ns)-1)<.001, (code,face)
                normals.append(u.Vector(*ns))
                uv.append(u.Vector2D(s0,1-t0))
            else:
                normals.append(normal)
                uv.append(u.Vector2D(p[(axis+1)%3]*.02, p[(axis+2)%3]*.02))
    dm = u.DynamicMesh()
    buffers = prop(u.GeometryScriptSimpleMeshBuffers(), vertices=positions, normals=normals,
                   vertex_colors=colors, triangles=triangles, uv0=uv)
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(dm, buffers)
    options = prop(u.GeometryScriptCreateNewStaticMeshAssetOptions(), enable_collision=False,
                   enable_recompute_tangents=True)
    obj, result = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(
        dm, folder+"/"+name, options)
    assert obj, (code, result)
    if __name__ == "dawn_preview":
        source = assets.load_asset("/Game/Shift/"+name)
        assert source and source.get_material(0)
        obj.set_material(0,source.get_material(0))
    else:
        obj.set_material(0, finish if code in codes else warehouse)
    assert assets.save_loaded_asset(obj)
    return obj


if __name__ == "dawn_preview":
    # Only the dedicated review script supplies these inputs. Keep released assets intact.
    assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve() == (root/"Saved/Dawn14").resolve()
    assert (detail_folder.startswith("/Game/Dawn/Detail_") or detail_folder=="/Game/Dawn/Kit") and ".." not in detail_folder
    folder = detail_folder
    assert set(details) <= data.keys()
    models = {key:create(key,val) for key,val in details.items()}
else:
    models = {key:create(key,val) for key,val in data.items()}
    for row in items:
        prop(row, model=models[str(row.get_editor_property("code"))])
    klass = u.load_class(None, "/Script/MyProject.D2Catalog")
    catalog = existing("DA_Shift") or tools.create_asset("DA_Shift", folder, klass,
                                                         prop(u.DataAssetFactory(), data_asset_class=klass))
    prop(catalog, items=items, gloves=base.get_editor_property("gloves"))
    assert assets.save_loaded_asset(catalog, False)
    u.log("SHIFT imported 46 Blender meshes and 24 catalog entries")
