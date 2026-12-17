"""DOCK 07. Run only in the dedicated factory-default Blender session."""
from pathlib import Path
import json
import math
import bpy
from mathutils import Matrix, Vector

root = Path(__file__).resolve().parents[1]
work = root / "Saved/BlendLab"
dawn = globals().get("dawn_study")
out = dawn["out"] if dawn else root / "ArtSource/Dock07"
out.mkdir(parents=True, exist_ok=True)
assert not bpy.data.filepath and not bpy.context.scene.get("custom"), "Use a fresh project session"
assert {o.name for o in bpy.data.objects} <= {"Camera", "Cube", "Light", "MCP_Test"}
bpy.ops.object.select_all(action="SELECT")
bpy.ops.object.delete(use_global=False)
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'
scene.unit_settings.scale_length = .01
bpy.ops.import_scene.fbx(filepath=str(work / "Rig.fbx"), use_anim=False,
                         ignore_leaf_bones=False, automatic_bone_orientation=False)
rig, = [o for o in scene.objects if o.type == "ARMATURE"]
# The UE FBX root is represented by Blender's armature object. UE strips
# objects named Armature, which would leave pelvis and the IK roots separate.
rig.name = "root"
# Use reference joint positions in cm. The template surface is never exported.
for obj in list(scene.objects):
    if obj != rig:
        bpy.data.objects.remove(obj, do_unlink=True)
bpy.context.view_layer.update()
bones = {b.name: rig.matrix_world @ b.head_local for b in rig.data.bones}
up = Vector((0, 0, 1))
side = bones["upperarm_l"] - bones["upperarm_r"]
side.z = 0
side.normalize()
front = side.cross(up)
if (bones["ball_l"] - bones["foot_l"]).dot(front) < 0:
    front.negate()
right = up.cross(front)
frame = Matrix((right, -front, up)).transposed()
assert 140 < bones['head'].z < 185, str(bones['head'])
parts = []
materials = {}

# Linear RGB, metal and roughness. Match UE material slots by name.
palette = {
    "Canvas": ((.053,.074,.095), .02, .78),
    "Rubber": ((.018,.026,.034), .03,.63),
    "Slate": ((.13,.165,.20), .44,.43),
    "Signal": ((.93,.175,.018), .22,.38),
    "Trim": ((.51,.57,.58), .71,.29),
    "Amber": ((.57,.19,.025), .68,.15),
    "Ivory": ((.78,.72,.54), .08,.47),
}
if dawn:
    palette.update(dawn["palette"])
(out / "palette.json").write_text(json.dumps(palette, indent=2)+"\n")
for name, (rgb, metal, rough) in palette.items():
    m = materials[name] = bpy.data.materials.new(name)
    m.diffuse_color = (*rgb, 1)
    m.use_nodes = True
    bs = m.node_tree.nodes.get("Principled BSDF")
    bs.inputs["Base Color"].default_value = (*rgb,1)
    bs.inputs["Metallic"].default_value = metal
    bs.inputs["Roughness"].default_value = rough
    if name != "Amber":
        tex = m.node_tree.nodes.new("ShaderNodeTexNoise")
        tex.inputs["Scale"].default_value = 95 if name == "Canvas" else 42
        bump = m.node_tree.nodes.new("ShaderNodeBump")
        bump.inputs["Strength"].default_value = .23
        bump.inputs["Distance"].default_value = .04
        m.node_tree.links.new(tex.outputs["Fac"], bump.inputs["Height"])
        m.node_tree.links.new(bump.outputs[0], bs.inputs["Normal"])

def register(o, bone, mat):
    parts.append(o)
    o.data.materials.append(materials[mat])
    if bone:
        o.vertex_groups.new(name=bone).add(range(len(o.data.vertices)), 1, 'REPLACE')
    return o

def plate(bone, mat, xyz, size, radius=.4, angle=0, base=None):
    org, axes = base or (bones[bone], frame)
    bpy.ops.mesh.primitive_cube_add(size=1)
    o = bpy.context.object
    o.data.transform(Matrix.Diagonal((*size, 1.)))
    o.matrix_world = Matrix.Translation(org + axes @ Vector(xyz)) @ axes.to_4x4() @ Matrix.Rotation(math.radians(angle), 4, 'Y')
    if radius:
        b = o.modifiers.new("Rolled edges", "BEVEL")
        b.width = min(radius, min(size)*.46)
        b.segments = 3
        b.harden_normals = True
        bpy.ops.object.modifier_apply(modifier=b.name)
    return register(o, bone, mat)

def shell(bone, mat, profile, base=None, power=.8, count=24, arc=math.pi):
    # Cross sections (height, half-width, half-depth, optional forward shift).
    org, axes = base or (bones[bone], frame)
    verts, faces = [], []
    full = arc == math.pi
    n = count if full else count+1
    def signed(x):
        return math.copysign(abs(x)**power, x)
    for j,(z,x,y,*shift) in enumerate(profile):
        for i in range(n):
            a = -arc + 2*arc*i/count
            v = Vector((x*signed(math.sin(a)), -y*signed(math.cos(a))-sum(shift), z))
            verts.append(org + axes @ v)
            if j and i<count:
                k = (j-1)*n
                p,q = k+i,k+(i+1)%n
                faces.append((p,q,q+n,p+n))
    if full:
        faces.extend([tuple(reversed(range(n))),tuple(range(len(verts)-n,len(verts)))])
    mesh = bpy.data.meshes.new(mat)
    mesh.from_pydata(verts, [], faces)
    mesh.update()
    for p in mesh.polygons:
        p.use_smooth = len(p.vertices)==4
    o = bpy.data.objects.new(mat,mesh)
    scene.collection.objects.link(o)
    return register(o,bone,mat)

def band(bone, mat, z, r, h, base=None, depth=1):
    shell(bone,mat,[(z-h/2,r*.95,r*.95*depth),(z-h*.36,r,r*depth),
                    (z+h*.36,r,r*depth),(z+h/2,r*.95,r*.95*depth)],base)

def badge(bone,loc,s):
    x,y,z=loc
    for u,v,w,h in [(-1.9,0,.7,4),(-.18,0,.7,4),(-1,1.75,2.55,.6),
                    (-1,-1.75,2.55,.6),(1.65,1.75,2.15,.6),(2,0,.7,4)]:
        plate(bone,"Ivory",(x+s*u,y-(.05 if v else 0),z+s*v),(w*s,.24,h*s),.04,
              13 if u==2 else 0)

# Wraparound face shield, compression seal, crown and ear units.
head = 'head'
shell(head,'Rubber',[(-5,7,8),(-1,10,11),(8,11,12),(15,9,11),(18,5,6)])
shell(head,'Slate',[(-2,10,11),(3,11.1,12.5),(12,11.9,13),(16,10.8,12),(19,8,9),(20,5,6)])
shell(head,'Rubber',[(-1,10.7,13.2),(2,12,14),(12,12.4,14.6),(14,11.8,14)],arc=1.57)
shell(head,'Amber',[(.2,11.9,14.4),(3,12.55,15.2),(9,12.65,15.5),(12.65,12.7,15.15)],power=.78,arc=1.39)
shell(head,'Signal',[(12.7,12.6,15.4),(13.9,12.4,15),(14.3,12.2,14.6)],arc=1.6)
shell(head,'Slate',[(-5.4,7.8,11,2),(-3.8,9,12.1,2),(-1,10.6,13.1,1),(.3,11,13.2,1)],arc=1.42)
for s in (-1,1):
    plate(head,"Rubber",(s*11.45,0,5),(3.5,8,12),1.6)
    plate(head,"Slate",(s*12.5,0,5),(2.4,6.6,9.5),1.1)
    plate(head,"Signal",(s*13.8,0,5),(.48,3,6),.2)
    plate(head,"Signal",(s*4,0,19.55),(2.3,12,1),.42,10*s)
    for i in range(3):
        plate(head,"Rubber",(s*(1.25+i*1.2),-14.12,-2.5),(.62,.46,2),.2,14*s)
    plate(head,"Trim",(s*8,-10,14.8),(2,1.2,.55),.2)

# Jacket, reinforced collar, harness and service panel.
hip = bones["pelvis"]
neck = bones["neck_01"]
top = neck.z-hip.z
belt = (hip,frame)
chest = (hip+up*(top-17),frame)
shell("pelvis","Canvas",[(-10,14,10),(-5,18,12),(7,17,12),(13,16,10)],belt)
shell("spine_02","Canvas",[(3,16,11),(11,16.4,11.5),(14,15,10.8),(19,17,11.5),(26,17,12),(32,18,12)],belt)
shell("spine_04","Canvas",[(-14,16,11),(-5,19,12),(6,21,13),(11,20,11),(15,12,9)],chest)
band("neck_01","Rubber",2,9,15)
band("spine_05","Slate",-.8,12,6,(neck,frame))
band("spine_05","Signal",1,12.3,1,(neck,frame))
band("pelvis","Rubber",6,18.3,6,belt,.7)
plate("pelvis","Trim",(0,-13,6),(7,1.5,4),.6,base=belt)
plate("pelvis","Rubber",(0,-13.85,6),(4,.5,2),.3,base=belt)
for s in (-1,1):
    plate("spine_04","Rubber",(s*11,-10.7,1),(5,3,25),1,9*s,chest)
    plate("spine_04","Signal",(s*11.8,-12.45,6),(3.2,.6,9),.23,9*s,chest)
    plate("spine_04","Trim",(s*11,-12.75,1),(4,.75,2),.3,9*s,chest)
    plate("spine_04","Canvas",(s*7.6,-12,-7),(12,4.4,10),1,0,chest)
    plate("spine_04","Slate",(s*7.6,-14,-5),(12.4,1.3,4),.6,0,chest)
    plate("spine_04","Rubber",(s*7.6,-14.8,-7),(2.2,.55,5),.16,0,chest)
    plate("pelvis","Slate",(s*16,-6,3),(7,7,12),1.1,base=belt)
    plate("pelvis","Signal",(s*16,-9.6,5),(6,.55,1.2),.24,base=belt)
plate("spine_04","Slate",(0,-12.4,4),(15,2.5,11),1,base=chest)
plate("spine_04","Rubber",(0,-13.8,4),(12,.7,8),.3,base=chest)
badge("spine_04",(0,-14.29,hip.z+top-13-bones["spine_04"].z),1.34)
plate("spine_04","Rubber",(0,11,0),(26,6,28),2,base=chest)
plate("spine_04","Slate",(0,14,1),(22,3,23),1.4,base=chest)
for i in range(4):
    plate("spine_04","Signal" if i==0 else "Rubber",(0,15.6,8-4*i),(17,.6,1.5),.2,base=chest)

# Seamed utility vest, webbing, buckles and edge piping.
for s in (-1,1):
    plate("spine_02","Rubber",(s*7.7,-10.2,16),(13,3,12),1.35,base=belt)
    for i in range(3):
        plate("spine_02","Canvas",(s*7.7,-11.8,12.5+3.5*i),(12,.9,2.45),.38,base=belt)
        plate("spine_02","Slate",(s*11,-12.26,12.5+3.5*i),(.75,.23,2.25),.08,base=belt)
    plate("pelvis","Slate",(s*9.4,-11.42,6),(4,2,6.4),.55,base=belt)
    plate("pelvis","Signal",(s*9.4,-12.56,6),(2,.4,2.4),.15,base=belt)
    for i in range(3):
        plate(head,"Rubber",(s*10.5,6+i*1.5,6),(.9,.75,5),.28)
    plate("spine_04","Signal",(s*9.5,15.7,1),(1.2,.66,16),.27,0,chest)
plate("spine_02","Trim",(0,-12,16),(.45,.54,14),.14,base=belt)
for i in range(4):
    band("spine_02","Rubber",11+i*3.6,16.25+i*.33,1.2,belt,.705)

# Local Z goes towards the parent joint. Rounded overlaps retain joint coverage.
def segment(start, end):
    a,b = bones[start],bones[end]
    z = (a-b).normalized()
    x = z.cross(front).normalized()
    return (a,Matrix((x,z.cross(x),z)).transposed()), (a-b).length

def limb(bone, end, wide, narrow):
    base,len_cm = segment(bone,end)
    prof = []
    for t,k in [(1.10,.63),(1.02,.91),(.95,1),(.88,1.04),(.8,1),(.74,1.06),
                (.69,1),(.55,1),(.28,1.06),(.12,1.04),(-.02,.95),(-.1,.67)]:
        r = (wide+(narrow-wide)*t)*k
        prof.append((-len_cm*t,r,r*1.09))
    if dawn and dawn.get("cloth"):
        dawn["cloth"](globals(),bone,base,len_cm,wide,narrow)
    else:
        shell(bone,"Canvas",prof,base,.92)
    return base,len_cm

for s in ("_l","_r"):
    ua,la,h = "upperarm"+s,"lowerarm"+s,"hand"+s
    th,ca,ft = "thigh"+s,"calf"+s,"foot"+s
    base,n = limb(ua,la,8.4,6.2)
    shell(ua,"Slate",[(-12,8.7,9.4),(-9,9.5,10),(-2,10,11),(4,9,9.6),(7,6,7),(8,3,4)],base)
    band(ua,"Signal",-11,9.6,3,base,1.08)
    band(ua,"Ivory",-14,8.6,.9,base,1.11)
    base,n = limb(la,h,6.85,4.4)
    band(la,"Rubber",-2,7.6,7,base)
    band(la,"Slate",5-n,6.1,7,base)
    band(la,"Signal",6-n,6.25,1.5,base)
    # Full-body gloves follow hand and finger bones.
    hand,end = segment(h,"middle_01"+s)
    shell(h,"Rubber",[(-end-1,4.2,3.2),(-end*.55,5,3.4),(0,4.5,3.9),(2,3.7,3.5)],hand)
    for finger in ("thumb","index","middle","ring","pinky"):
        for i in range(1,4):
            joint = f"{finger}_0{i}{s}"
            if i<3:
                basis,n = segment(joint,f"{finger}_0{i+1}{s}")
            else:
                basis = (bones[joint],basis[1])
                n = 2.7
            r = 1.35 if finger=="thumb" else 1.16
            shell(joint,"Rubber",[(-n-.35,r*.7,r*.7),(-n,r,r),(0,r,r),(.6,r*.83,r*.83)],basis,1,10)
    base,n = limb(th,ca,10,7.5)
    band(th,"Rubber",-n*.48,10.2,3,base,1.08)
    plate(th,"Canvas",(0,-9.4,-n*.45),(12,4,14),1,base=base)
    plate(th,"Slate",(0,-11.35,-n*.38),(12.2,1.5,4.8),.65,base=base)
    plate(th,"Signal",(0,-12.3,-n*.38),(6,.6,1),.22,base=base)
    base,n = limb(ca,ft,8.2,5.6)
    band(ca,"Rubber",-2,8.6,9,base)
    plate(ca,"Rubber",(0,-7,-2),(14,7,16),2.8,base=base)
    plate(ca,"Slate",(0,-9.4,-2),(12,4,13),1.8,base=base)
    for i in (-1,1):
        plate(ca,"Trim",(4*i,-11.5,-2),(.9,.5,4),.2,base=base)
    plate(ca,"Signal",(0,-11.5,1),(6,.65,1),.2,base=base)
    for j in range(3):
        plate(ca,"Slate",(0,-7.5,-13-j*3),(8-j,1.45,1.7),.55,base=base)
    band(ca,"Rubber",10-n,7.8,16,base,1.1)
    band(ca,"Signal",17-n,8.2,1.6,base,1.1)
    floor = -bones[ft].z
    plate(ft,"Rubber",(0,-6,floor+6.8),(14,29,12),4)
    plate(ft,"Slate",(0,-14,floor+6),(14.4,14,8),3)
    plate(ft,"Rubber",(0,-6,floor+1.9),(15,30,3.8),1.25)
    for t in (-1,1):
        plate(ft,"Signal",(t*6.9,-6,floor+5),(.8,6,1.5),.28)
    for j in range(4):
        plate(ft,"Canvas",(0,-5-j*1.6,floor+12-j*.46),(10,1,1),.46,(-1)**j*5)

def finish(name, skinned):
    bpy.ops.object.select_all(action='DESELECT')
    for o in parts:
        o.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    model = bpy.context.object
    model.name = model.data.name = name
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=1.12, island_margin=.002)
    bpy.ops.object.mode_set(mode='OBJECT')
    if skinned:
        if dawn:
            rig.data.pose_position = "REST"
        model.parent = rig
        model.modifiers.new("DockRig","ARMATURE").object = rig
        rig.select_set(True)
        bpy.context.view_layer.update()
    bpy.ops.export_scene.fbx(filepath=str(out/(name+".fbx")), use_selection=True,
                             add_leaf_bones=False, bake_anim=False, use_mesh_modifiers=True,
                             mesh_smooth_type='FACE', use_custom_props=False)
    print(name, len(model.data.vertices),len(model.material_slots))
    parts.clear()
    return model

if dawn:
    dawn["tailor"](globals())
body = finish("SKM_Dock07",True)
# Local camera-space prop in UE centimetres, axes mapped on FBX export.
def glove(mat, pos, size, radius=.65):
    x,y,z = pos
    # Legacy UE static FBX import reflects Blender's Y; preserve the X grip axis.
    plate(None,mat,(x,-y,z),size,radius,
          base=(Vector(),Matrix.Identity(3)))

glove("Rubber",(-15,3,-15),(16,8,9),3.1)
glove("Canvas",(-21,3,-15),(20,9,9.7),3.1)
glove("Slate",(-18,3,-15),(2.5,9.6,10.1),1.12)
glove("Signal",(-18,3,-15),(.8,9.95,10.3),.38)
glove("Slate",(-12,3,-13),(6,9.4,6.8),2)
glove("Signal",(-12,3,-13),(1.6,9.7,7.1))
glove("Rubber",(-8,2,-7),(8,7.6,9),2.3)
glove("Slate",(-8,5.6,-7),(6,1.35,6.4))
for i in range(4):
    z = -4.65-i*1.8
    glove("Rubber",(-5,1,z),(4.5,8.5,1.86))
    glove("Canvas",(-4.8,4.4,z),(3.7,2.3,1.7))
    glove("Slate",(-3.1,2.6,z),(1,2.8,1.44))
glove("Rubber",(-8,-1.8,-4),(6,3,3),1.3)
glove("Signal",(-8,6.35,-7),(3,.45,1))
if dawn:
    dawn["stitch"](glove)
gloves = finish("SM_Dock07Gloves",False)
gloves.hide_render = True
gloves.hide_set(True)
rig.hide_set(True)

# Orthographic lookbook using consistent neutral lighting.
scene.render.engine = "CYCLES"
scene.cycles.samples = 6
scene.cycles.use_denoising = True
scene.render.resolution_percentage = 100
scene.render.resolution_x,scene.render.resolution_y = 640,800
scene.world.color = (.13,.15,.19)
scene.world.use_nodes = False
def aim(obj, target):
    obj.rotation_euler = (target-obj.location).to_track_quat('-Z','Y').to_euler()
center = Vector((0,0,92))
for u,v,w,power,color in [(-170,230,250,1250000,(1,.87,.72)),(165,140,148,750000,(.69,.81,1)),(100,-130,210,1700000,(1,.67,.38))]:
    bpy.ops.object.light_add(type="AREA", location=right*u+front*v+up*w)
    lamp = bpy.context.object
    lamp.data.energy = power
    lamp.data.color = color
    lamp.data.size = 135
    aim(lamp,center)
bpy.ops.object.camera_add()
cam = scene.camera = bpy.context.object
cam.data.type = "ORTHO"
cam.data.clip_end = 2000
for name,angle,scale,target in [("Side",90,222,center),("Back",180,222,center),("Detail",28,69,neck),("Front",0,222,center)]:
    a = math.radians(angle)
    cam.location = target + front*(400*math.cos(a))+right*(400*math.sin(a))+up*17
    aim(cam,target)
    cam.data.ortho_scale = scale
    scene.render.filepath = str((out if dawn else work)/(name+".png"))
    bpy.ops.render.render(write_still=True)
bpy.ops.object.select_all(action='DESELECT')
body.select_set(True)
bpy.context.view_layer.objects.active = body
bpy.ops.wm.save_as_mainfile(filepath=str(out/"Dock07.blend"))
