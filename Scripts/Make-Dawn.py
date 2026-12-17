"""Blender Lab MCP only. Dawn mesh passes, using local ProjectFPS originals."""
from pathlib import Path
import json
import math
import runpy
import bpy
from mathutils import Matrix, Vector

root = Path(__file__).resolve().parents[1]
stage = globals().get("stage","study")
assert stage in ("study","family","full")
out = root / "Saved" / {"study":"DawnArt","family":"DawnFamily","full":"DawnFinal"}[stage]
assert bpy.app.background and not (out/"Study.blend").exists()
out.mkdir(parents=True,exist_ok=True)
palette = {
    "Amber": ((.21,.075,.016),.62,.17),
    "Canvas": ((.073,.089,.093),.015,.86),
    "Rubber": ((.042,.047,.049),.05,.60),
    "Signal": ((.66,.176,.034),.11,.44),
    "Slate": ((.115,.149,.17),.35,.49)
}


def cloth(ctx,bone,base,length,wide,narrow):
    # Form diagonal compression folds around cuffs and the inside of bent limbs.
    org, axes = base
    rows = []
    for i in range(37):
        t = 1.10 - i/30
        r = (wide+(narrow-wide)*t)*(1+.065*math.sin(t*math.pi))
        r *= 1-.38*max(0,abs(t-.5)-.50)*10
        rows.append((-length*t,r,r*1.07))
    sleeve = ctx["shell"](bone,"Canvas",rows,base,.94,32)
    for v in sleeve.data.vertices:
        p = axes.transposed() @ (v.co-org)
        t = -p.z/length
        phase = p.z*1.61 + .48*p.x + 1.1*math.sin(.47*p.y+.16*p.z)
        bunch = math.exp(-((t-.74)/.19)**2)+.73*math.exp(-((t-.18)/.14)**2)
        ridge = .38*math.sin(phase) + .19*math.sin(phase*1.72)
        p.xy = p.xy * (1 + bunch*ridge/wide)
        v.co = org + axes @ p
    sleeve.data.update()


def tailor(ctx):
    # The original head and limb groups already carry the reference skeleton weights.
    bones = ctx["bones"]
    plate, shell = ctx["plate"], ctx["shell"]
    for obj in ctx["parts"]:
        mat = obj.data.materials[0].name
        group = obj.vertex_groups[0].name
        if group == "head" and mat == "Amber":
            for v in obj.data.vertices:
                delta = v.co - bones["head"]
                height = delta.z
                v.co.z += .45*math.cos(height*.28)
                v.co += ctx["front"] * (.62*math.sin(height*.235))
        if stage == "study" and mat == "Canvas" and group.startswith(("upperarm","lowerarm","thigh","calf")):
            for v in obj.data.vertices:
                delta = v.co-bones[group]
                phase = delta.z*1.52+.31*delta.y+delta.x*.54
                v.co.x += .21*math.sin(phase)
                v.co.y += .17*math.cos(phase+.9)
    shell("head","Rubber",[(11.9,12.8,15.3),(12.8,12.94,15.63),(13.15,12.82,15.3)],arc=1.49)
    shell("head","Trim",[(.27,12,14.82),(.51,12.1,14.98)],arc=1.35)
    for side in (-1,1):
        for z in (2.3,8.3):
            plate("head","Trim",(13.86*side,-1.5,z),(.47,1,1),.18)
        plate("spine_04","Rubber",(side*13.5,-10.35,6),(3.6,2.3,19),.85,side*7,ctx["chest"])
        for n in range(9):
            plate("spine_04","Canvas",(side*(13.27+.19*n),-11.56,.4+n*1.54),
                  (2.57,.43,.69),.19,side*7,ctx["chest"])
        for n in range(3):
            plate("spine_02","Trim",(side*13,-12.38,12.5+3.5*n),(.62,.3,.65),.13,base=ctx["belt"])
        if stage == "study":
            continue
        # Helmet rails, inset side guards and a padded collar.
        plate("head","Rubber",(side*10.35,-5,13.7),(2.3,10,1.45),.52)
        for i in range(4):
            plate("head","Trim",(side*11.52,-7.7+i*1.7,13.7),(.38,.84,1.03),.16)
        plate("head","Rubber",(side*7.5,-11.1,-1.65),(2.8,1.65,3.9),.59,side*17)
        plate("head","Slate",(side*7.5,-11.86,-1.6),(2.1,.63,3.1),.28,side*17)
        for i in range(3):
            plate("head","Rubber",(side*7.49,-12.23,-.8-i*.75),(1.6,.31,.32),.11)
        for i in range(4):
            plate("spine_04","Rubber",(side*7.65,-14.1,-10+i*1.31),(10.84,.5,.43),.14,base=ctx["chest"])
        plate("spine_04","Trim",(side*7.6,-15.02,-6.1),(2.48,.61,2.5),.28,base=ctx["chest"])
        plate("spine_04","Rubber",(side*7.6,-15.39,-6.1),(1.43,.38,1.4),.16,base=ctx["chest"])
        suffix = "_l" if side<0 else "_r"
        for prefix,child in [("upperarm","lowerarm"),("calf","foot")]:
            bone = prefix+suffix
            basis,n = ctx["segment"](bone,child+suffix)
            if prefix=="upperarm":
                plate(bone,"Canvas",(0,-9.82,-5.5),(10,1.52,7),.62,base=basis)
                for j in range(3):
                    plate(bone,"Ivory" if j==0 else "Rubber",(-1,-10.65,-4-j*1.44),(6-j, .42,.73),.18,base=basis)
            else:
                for z in (-8.5,-15.6):
                    ctx["band"](bone,"Rubber",z,8.52,2.35,basis,1.04)
                    plate(bone,"Trim",(0,-8.93,z),(4.25,.95,1.64),.32,base=basis)
        for j in range(6):
            ft = "foot"+suffix
            plate(ft,"Slate",(0,5.6-4.5*j,2.28-bones[ft].z),(15.3,2.81,2.67),.45)
    if stage != "study":
        for j in range(4):
            plate("spine_04","Rubber",(0,16.38,-5+j*3.4),(19,.85,1.62),.47,base=ctx["chest"])
        for i in range(3):
            ctx["band"]("neck_01","Canvas",2+i*1.49,10.12,.97)


def stitch(glove):
    # Raised cuff piping and double seam across the visible side of the hand.
    for n in range(10):
        glove("Canvas",(-19,6.95,-18.7+n*.72),(1.7,.53,.21),.09)
    for z in (-5,-6.6,-8.2,-9.8):
        glove("Canvas",(-6.3,-2.91,z),(2.3,.53,1.1),.24)
        for j in range(3):
            glove("Slate",(-6.92+j*.62,-3.18,z),(.34,.24,.83),.1)
    for j in range(2):
        glove("Canvas",(-8.6,-1.4,-4.05+j*.57),(4,3.8,.4),.18)


def decorate(obj,key):
    # Raised case trim, industrial fasteners and a different inspection mark per model.
    import bmesh
    mesh = obj.data
    bm = bmesh.new()
    bm.from_mesh(mesh)
    labels = {m.name.split(".")[0]:i for i,m in enumerate(mesh.materials)}
    def block(mat,x,y,z,w,d,h,tilt=0):
        transform = Matrix.Translation(Vector((x,y,z))*.01) @ Matrix.Rotation(tilt,4,"Y")
        transform @= Matrix.Diagonal((w*.01,d*.01,h*.01,1))
        verts = bmesh.ops.create_cube(bm,size=1,matrix=transform)["verts"]
        for v in verts:
            for face in v.link_faces:
                face.material_index = labels[mat]
    if key[1:].isdigit():
        family = "VWTPSN".index(key[0])
        variant = int(key[-1])
        h = [7.2,7.9,10,5.6,6,9][family]
        edge = 4 if family in (2,5) else 3.2
        nose = [17,20,19.5,17,10,9][family]
        back = [-13,-20,-19,-15,-13.5,-14.5][family]
        length = [9,6,10,13,5,7][family]
        for s in (-1,1):
            y = s*(edge+.61)
            x = nose-length*.5-1.25
            for sign in (-1,1):
                block("iron",x,y,2+sign*(h*.5-.90),length,.39,.48)
                block("zinc",x-1.1,y+s*.21,2+sign*(h*.5-.9),length*.44,.1,.18)
            # Number of witness marks follows the model index. Preserve the paint mask.
            block("band",back+3.8,y,2+h*.25,4.25,.45,1.4)
            for j in range(variant):
                block("paint" if j==0 else "zinc",back+2.56+j*.75,y+s*.24,2+h*.25,.38,.14,.88,.27)
            for j in range(3):
                block("void",back+2.1+j*.96,y,1.28,.54,.52,1.61,-.21)
            # Recessed latches on the aft shell, kept clear of the hand.
            block("carbon",back+1.03,y,2,1.2,.75,h*.61)
            for z in (1.,3.):
                block("zinc",back+1.05,y+s*.4,z,.52,.24,.52,.785)
                block("void",back+1.05,y+s*.54,z,.34,.10,.1,.58)
        for j in range(4+family%3):
            block("iron",nose-2-j*1.19,0,2+h*.5+.91,.74,3.38,.56)
    elif key == "Crate":
        for side in (-1,1):
            for i in (-1,1):
                for z in (-53,53):
                    block("iron",side*72.9,i*53,z,4,23,8)
                    for offset in (-7,7):
                        block("zinc",side*75,i*53+offset,z,1.5,3,3)
                block("band",side*73.2,i*46,10,3.1,21,8)
                for j in range(3):
                    block("ivory",side*74.9,i*46,12-j*2,.42,15-j*3,.78)
    elif key in ("CargoA","CargoB"):
        for side in (-1,1):
            for k in (-1,1):
                block("iron",side*268,k*82,-20,6,7,157)
                for z in (-89,-10,50):
                    block("zinc",side*271,k*82,z,4,12,5)
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()


# Regenerate a second body and gloves without updating the released Dock07 folder.
if stage != "family":
    assert not bpy.data.filepath and not (out/"Dock07.blend").exists()
    ctx = runpy.run_path(str(root/"Scripts/Make-Dock07.py"),
                         init_globals={"dawn_study":dict(out=out,tailor=tailor,stitch=stitch,
                             palette=palette,cloth=None if stage=="study" else cloth)})
scene = bpy.data.scenes.new("Dawn Detail Study")
scene.unit_settings.system = "METRIC"
bpy.context.window.scene = scene
names = ["V02","S01","Crate","CargoA"]
if stage == "family":
    names = ["V02","W01","T01","P01","S01","N01","Crate","CargoA"]
elif stage == "full":
    names = [item["id"] for item in json.loads((root/"Saved/Shift/index.json").read_text())]
    assert len(set(names)) == 46
with bpy.data.libraries.load(str(root/"ArtSource/Shift/Shift.blend"),link=False) as (src,dst):
    assert set(names) <= set(src.meshes)
    dst.meshes = names.copy()
meshes = {m.name.split(".")[0]:m for m in dst.meshes}
output = {}
for i,key in enumerate(names):
    obj = bpy.data.objects.new(key,meshes[key])
    scene.collection.objects.link(obj)
    obj.location.y = i*4
    # Restore shared topology on glTF hard edges before rolling the exterior edges.
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.remove_doubles(threshold=.000001)
    bpy.ops.object.mode_set(mode="OBJECT")
    if stage != "study":
        decorate(obj,key)
    bevel = obj.modifiers.new("Painted edge radius","BEVEL")
    bevel.width = .00067 if key[1:].isdigit() else .0028
    bevel.segments = 2
    bevel.angle_limit = math.radians(52)
    bevel.harden_normals = True
    bpy.ops.object.modifier_apply(modifier=bevel.name)
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=1.13,island_margin=.004)
    bpy.ops.object.mode_set(mode='OBJECT')
    mesh = obj.data
    assert not mesh.validate(verbose=True)
    mesh.calc_loop_triangles()
    # Rounding coplanar corners can collapse a sliver at the bevel limit.
    faces = [t for t in mesh.loop_triangles if t.area > 1.e-12]
    assert len(faces) > .97*len(mesh.loop_triangles),key
    attrs = [m.name.split(".")[0] for m in mesh.materials]
    points = [[100*v.co.x,-100*v.co.y,100*v.co.z] for v in mesh.vertices]
    triangles = [[*t.vertices,attrs[t.material_index]] for t in faces]
    uv = [[list(mesh.uv_layers.active.data[n].uv) for n in t.loops] for t in faces]
    # UV seams and hard edges belong to individual triangle corners, not positions.
    def normal_at(n,face):
        value = mesh.corner_normals[n].vector
        if value.length < .99:
            value = face.normal
        return [value.x, -value.y, value.z]
    normals = [[normal_at(n,t) for n in t.loops] for t in faces]
    output[key] = dict(points=points,triangles=triangles,uv=uv,normals=normals)
(out/"Details.json").write_text(json.dumps(output,separators=(",",":"),allow_nan=False),encoding="utf-8")
assert bpy.ops.wm.save_as_mainfile(filepath=str(out/"Study.blend")) == {"FINISHED"}
