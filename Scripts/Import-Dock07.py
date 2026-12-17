"""UE 5.9 import for DOCK 07, in an Editor commandlet with legacy FBX enabled."""
import json
from pathlib import Path
import unreal as ue

art = Path(__file__).resolve().parents[1] / "ArtSource/Dock07"
dest = "/Game/Characters/Dock07"
if __name__ == "dawn_operator":
    root = Path(__file__).resolve().parents[1]
    assert Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())).resolve() == root/"Saved/Dawn14"
    art = root / "Saved/DawnFinal"
    dest = "/Game/Dawn/Operator"
ref = ue.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple")
skeleton = ref.get_editor_property("skeleton")
tools = ue.AssetToolsHelpers.get_asset_tools()
assets = ue.EditorAssetLibrary
ml = ue.MaterialEditingLibrary

def prop(obj, **kv):
    for k,v in kv.items():
        obj.set_editor_property(k,v)
    return obj

def material(name, rgb, metal, rough):
    label = "M_D07_" + name
    path = dest + "/" + label
    if assets.does_asset_exist(path):
        return assets.load_asset(path)
    m = tools.create_asset(label, dest, ue.Material, ue.MaterialFactoryNew())
    prop(m,two_sided=True)
    ml.set_base_material_usage(m,ue.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    def node(kind,x,y,**params):
        return prop(ml.create_material_expression(m,getattr(ue,"MaterialExpression"+kind),x,y),**params)
    def output(expr,channel):
        assert ml.connect_material_property(expr,"",getattr(ue.MaterialProperty,"MP_"+channel))
    col = node("Constant3Vector",-750,-240,constant=ue.LinearColor(*rgb,1))
    if name != "Amber":
        noise = node("Noise",-750,60,levels=2,scale=3.7 if name=="Canvas" else 1.6,
                     output_min=.7,output_max=1.22)
        assert ml.connect_material_expressions(node("LocalPosition",-1100,50),"",noise,"")
        tint = node("Multiply",-350,-200)
        assert ml.connect_material_expressions(noise,"",tint,"A")
        assert ml.connect_material_expressions(col,"",tint,"B")
        col=tint
    output(col,"BASE_COLOR")
    output(node("Constant",-350,120,r=metal),"METALLIC")
    output(node("Constant",-350,270,r=rough),"ROUGHNESS")
    if name=="Amber":
        output(node("Constant3Vector",-350,400,constant=ue.LinearColor(.24,.054,.005,1)),"EMISSIVE_COLOR")

    assert assets.save_loaded_asset(m)
    return m

def import_mesh(name,body,mats):
    opts = prop(ue.FbxImportUI(),automated_import_should_detect_type=False,
                import_mesh=True,import_as_skeletal=body,import_materials=False,
                import_textures=False,import_animations=False)
    if body:
        opts.mesh_type_to_import = ue.FBXImportType.FBXIT_SKELETAL_MESH
        opts.skeleton = skeleton
        data = prop(opts.skeletal_mesh_import_data,update_skeleton_reference_pose=False,
                    use_t0_as_ref_pose=False,import_morph_targets=False)
        prop(opts,create_physics_asset=False,physics_asset=ref.get_editor_property("physics_asset"))
    else:
        opts.mesh_type_to_import = ue.FBXImportType.FBXIT_STATIC_MESH
        data = prop(opts.static_mesh_import_data,combine_meshes=True,auto_generate_collision=False)
    data.normal_import_method = ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
    task = prop(ue.AssetImportTask(),filename=str(art/(name+".fbx")),destination_path=dest,
                destination_name=name,automated=True,replace_existing=True,save=False,options=opts)
    tools.import_asset_tasks([task])
    result, = [obj for obj in task.get_objects() if isinstance(obj,ue.SkeletalMesh if body else ue.StaticMesh)]
    assert result.get_name() == name
    if body:
        assert result.get_editor_property("skeleton") == skeleton
    used=set()
    field="materials" if body else "static_materials"
    slots=list(result.get_editor_property(field))
    for slot in slots:
        key=str(slot.get_editor_property("material_slot_name"))
        slot.set_editor_property("material_interface",mats[key])
        used.add(key)
    result.set_editor_property(field,slots)
    assert {"Canvas","Rubber","Signal","Slate"} <= used
    assert assets.save_loaded_asset(result,False)
    print("DOCK07 imported",result.get_path_name(),sorted(used))

mats = {k:material(k,*v) for k,v in json.loads((art/"palette.json").read_text()).items()}
import_mesh("SKM_Dock07",True,mats)
import_mesh("SM_Dock07Gloves",False,mats)
