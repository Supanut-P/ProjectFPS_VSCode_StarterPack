"""Apply the Dawn materials to an isolated UE project."""
import unreal as u
import hashlib
from pathlib import Path

root = Path(__file__).resolve().parents[1]
lab = root / "Saved/Dawn14"
assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve() == lab.resolve()
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
ml = u.MaterialEditingLibrary
shader = Path(__file__).with_name("Dawn-Surface.ush").read_text(encoding="utf-8")
revision = hashlib.sha256(shader.encode()+Path(__file__).read_bytes()).hexdigest()[:10]
folder = "/Game/Dawn/R"+revision


def prop(obj, **attrs):
    for name, value in attrs.items():
        obj.set_editor_property(name,value)
    return obj


grain = None
if __name__ == "dawn_operator":
    source = root/"Saved/DawnFinal/T_Dawn_Grain_N.tga"
    path = folder+"/"+source.stem
    if not assets.does_asset_exist(path):
        task = prop(u.AssetImportTask(),filename=str(source),destination_path=folder,
                    automated=True,replace_existing=False,save=True)
        tools.import_asset_tasks([task])
    grain = assets.load_asset(path)
    assert grain and grain.blueprint_get_size_x() == 2048
    prop(grain,compression_settings=u.TextureCompressionSettings.TC_NORMALMAP,srgb=False)
    assert assets.save_loaded_asset(grain,False)


def material(name, kind, metal, fill=.05, rgb=(.1,.1,.1), rough=.55):
    label = "M_Dawn_"+name
    path = folder+"/"+label
    if assets.does_asset_exist(path):
        return assets.load_asset(path)
    mat = tools.create_asset(label,folder,u.Material,u.MaterialFactoryNew())
    if kind in (5,6):
        prop(mat,two_sided=True)
        ml.set_base_material_usage(mat,u.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    def node(kind,x,y,**args):
        return prop(ml.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y),**args)

    def link(a,b,pin,channel=""):
        assert ml.connect_material_expressions(a,channel,b,pin),(label,pin)

    def output(a,pin):
        assert ml.connect_material_property(a,"",getattr(u.MaterialProperty,"MP_"+pin)),pin

    if grain and kind in (6,7):
        # Reuse one tiled 2K surface only on nearby garments, gloves and equipment.
        tile = 3.0 if kind==6 else 1.6
        coord = node("TextureCoordinate",-960,530,u_tiling=tile,v_tiling=tile)
        sample = node("TextureSample",-520,530,texture=grain,
                      sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        link(coord,sample,"UVs")
        output(sample,"NORMAL")
    sources = dict(P=node("LocalPosition",-1040,-640), W=node("WorldPosition",-1040,-430),
                   N=node("PixelNormalWS",-1040,-225), V=node("CameraVectorWS",-1040,-55),
                   C=node("VertexColor",-1040,90))
    if kind==7:
        sources["Finish"]=node("VectorParameter",-1040,310,parameter_name="Finish",
                                 default_value=u.LinearColor(1,.32,.025,1))
    if kind==6:
        sources["Dye"]=node("Constant3Vector",-1040,310,constant=u.LinearColor(*rgb,1))
    if kind==8:
        sources["Illumination"]=sources["C"]
    code = "#define SURFACE "+str(kind)+"\n"+shader.replace("Dye.a",str(rough))+"\n#undef SURFACE\n"
    art = node("Custom",-650,-200,description=label,code=code,
               output_type=u.CustomMaterialOutputType.CMOT_FLOAT4,
               inputs=[prop(u.CustomInput(),input_name=key) for key in sources])
    for key,expr in sources.items():
        link(expr,art,key,"A" if key=="Illumination" else "")
    color = node("ComponentMask",-370,-330,r=True,g=True,b=True,a=False)
    roughness = node("ComponentMask",-370,25,r=False,g=False,b=False,a=True)
    link(art,color,"")
    link(art,roughness,"")
    output(color,"BASE_COLOR")
    output(roughness,"ROUGHNESS")
    output(node("Constant",-350,170,r=metal),"METALLIC")
    bounce = node("Multiply",-140,-100,const_b=fill)
    link(color,bounce,"A")
    if kind == 8:
        # Only the translucent panels and lamp tubes carry full vertex alpha.
        emission = node("Multiply",80,-60)
        link(bounce,emission,"A")
        link(sources["C"],emission,"B","A")
        bounce = emission
    output(bounce,"EMISSIVE_COLOR")
    assert assets.save_loaded_asset(mat,False)
    return mat


def assign(mesh, mat):
    model = assets.load_asset("/Game/Shift/SM_"+mesh)
    assert model and model.get_num_sections(0)==1, mesh
    model.set_material(0,mat)
    assert assets.save_loaded_asset(model,False)


codes = sorted(str(row.get_editor_property("code")) for row in
               assets.load_asset("/Game/Shift/DA_Shift").get_editor_property("items"))
assert len(set(codes)) == len(codes) == 24
assigned = set()
for label, kind, metal, names in (
        ("Concrete",1,.01,["Floor"]),("Paint",2,.24,["CargoA","CargoB","DrumA","DrumB"]),
        ("Timber",3,.065,["Crate"]),("Zinc",4,.19,["Wall","BayA","BayB","Barrier","Pier","Dock","Ramp","Gantry"]),
        ("Steel",4,.43,["Roof","Truss"]),("Finish",7,.43,codes),
        ("Skylight",8,.04,["Frost"]),("Fixture",8,.15,["Light"]),
        ("Enamel",9,.09,["Lane","MarkA","MarkB","Beacon"])):
    fill = {"Finish":.119,"Skylight":.44,"Fixture":1.28,"Enamel":.085}.get(label,.045)
    mat = material(label,kind,metal,fill)
    for name in names:
        assert name not in assigned
        assign(name,mat)
        assigned.add(name)
assert len(assigned) == 46

cloth = {
    "Canvas": ((.073,.089,.093),.015,.86),
    "Slate": ((.115,.149,.17),.35,.49),
    "Rubber": ((.042,.047,.049),.05,.60),
    "Signal": ((.66,.176,.034),.11,.44),
    "Trim": ((.46,.5,.485),.62,.32),
    "Ivory": ((.73,.706,.52),.11,.49)
}
mats = {k:material(k,6,metal,.071,rgb,rough) for k,(rgb,metal,rough) in cloth.items()}
mats["Amber"] = material("Visor",5,.56,.32)
for name,field in (("SKM_Dock07","materials"),("SM_Dock07Gloves","static_materials")):
    model = assets.load_asset(("/Game/Dawn/Operator/" if __name__=="dawn_operator" else "/Game/Characters/Dock07/")+name)
    slots = list(model.get_editor_property(field))
    for slot in slots:
        key = str(slot.get_editor_property("material_slot_name"))
        prop(slot,material_interface=mats[key])
    model.set_editor_property(field,slots)
    assert assets.save_loaded_asset(model,False)
print("DAWN material assignments complete")
