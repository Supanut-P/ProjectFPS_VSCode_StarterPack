"""UE 5.9 Python commandlet, with GeometryScripting and EditorScriptingUtilities.
Input: Saved/ArtLab/Kit.zip (Kenney Blaster Kit 2.1, see Docs/ASSET_REGISTER.csv).
Build meshes once, then update catalog rows on subsequent runs.
"""
import hashlib
import math
from pathlib import Path
import zipfile
import unreal as u

root = Path(__file__).resolve().parents[1]
source = root / "Saved/ArtLab/Kit.zip"
assert hashlib.sha256(source.read_bytes()).hexdigest() == "91e3093e95427d59625e7e2ce2d0399b861600160fd0b4ada7714796b67cea8c"
kit = zipfile.ZipFile(source)
folder = "/Game/Armory"
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
ml = u.MaterialEditingLibrary


def prop(obj, **kwargs):
    for key, value in kwargs.items():
        obj.set_editor_property(key, value)
    return obj


def load(name):
    path = folder + "/" + name
    return assets.load_asset(path) if assets.does_asset_exist(path) else None


def finish_material():
    existing = load("M_Forged")
    if existing:
        return existing
    mat = tools.create_asset("M_Forged", folder, u.Material, u.MaterialFactoryNew())
    def node(kind, x, y, **attrs):
        return prop(ml.create_material_expression(mat, getattr(u, 'MaterialExpression'+kind), x, y), **attrs)

    def link(a, b, pin, channel=""):
        assert ml.connect_material_expressions(a, channel, b, pin), pin

    def out(a, attribute):
        assert ml.connect_material_property(a, "", getattr(u.MaterialProperty, "MP_"+attribute))

    # Vertex channels: base reflectance, finish mask and light strip.
    vc = node("VertexColor", -1200, 20)
    paint = node("VectorParameter", -1200, 340, parameter_name="Finish", default_value=u.LinearColor(1,.32,.025,1))
    base = node("Multiply", -920, -180)
    link(vc, base, "A", "R")
    link(node("Constant3Vector",-1200,-210,constant=u.LinearColor(.78,.88,1,1)),base,"B")
    coat = node("LinearInterpolate",-660,-70)
    link(base, coat, "A")
    link(paint, coat, "B")
    link(vc, coat, "Alpha", "G")
    grain = node("Noise",-700,530,levels=2,scale=2.4,output_min=.64,output_max=1.08)
    link(node("LocalPosition",-1080,600),grain,"")
    color = node("Multiply",-300,0)
    link(coat,color,"A")
    link(grain,color,"B")
    out(color,"BASE_COLOR")
    light = node("Multiply",-310,370)
    link(vc,light,"A","B")
    link(paint,light,"B")
    out(light,"EMISSIVE_COLOR")
    out(node("Constant",-250,170,r=.43),"ROUGHNESS")
    out(node("Constant",-250,260,r=.38),"METALLIC")
    prop(mat,two_sided=True)
    assert assets.save_loaded_asset(mat)
    return mat


material = finish_material()
metal = (.29,0,0)
dark = (.052,0,0)
edge = (.52,0,0)
accent = (.19,.93,0)
led = (.12,1,1)
rubber = (.09,0,0)


class Shape:
    def __init__(self):
        self.positions, self.normals, self.colors, self.faces = [], [], [], []

    def face(self, points, color):
        # UE left-handed coordinates. Keep hard edges and an explicit normal per face.
        a,b,c = points[:3]
        x,y,z = (c[i]-a[i] for i in range(3))
        i,j,k = (b[n]-a[n] for n in range(3))
        normal = (y*k-z*j, z*i-x*k, x*j-y*i)
        mag = math.sqrt(sum(t*t for t in normal))
        if mag < 1e-7:
            return
        index = len(self.positions)
        for point in points:
            self.positions.append(u.Vector(*point))
            self.colors.append(u.LinearColor(*color,1))
            self.normals.append(u.Vector(*(t/mag for t in normal)))
        for n in range(2,len(points)):
            self.faces.append(u.IntVector(index,index+n-1,index+n))

    def panel(self, center, size, color, slope=0, cut=.22):
        x,y,z = center
        a,b,c = [v/2 for v in size]
        d = min(a,c)*cut
        loop = [(-a+d,-c),(a-d,-c),(a,-c+d),(a,c-d),(a-d,c),(-a+d,c),(-a,c-d),(-a,-c+d)]
        left,right = [[(x+h+slope*v,y+t,z+v) for h,v in loop] for t in (-b,b)]
        self.face(left[::-1],color)
        self.face(right,color)
        for i in range(len(left)):
            self.face([left[i-1],left[i],right[i],right[i-1]],color)

    def obj(self, letter, length):
        text = kit.read(f"Models/OBJ format/blaster-{letter}.obj").decode().splitlines()
        points = [tuple(map(float,l.split()[1:4])) for l in text if l.startswith("v ")]
        uv = [float(l.split()[1]) for l in text if l.startswith("vt ")]
        cx,cy,cz = [(min(row)+max(row))*.5 for row in zip(*points)]
        scale = length/(max(p[2] for p in points)-min(p[2] for p in points))
        verts = [((cz-z)*scale,(x-cx)*scale,(y-cy)*scale) for x,y,z in points]
        for l in text:
            if l.startswith("f "):
                f = [t.split("/") for t in l.split()[1:]]
                band = int(uv[int(f[0][1])-1]*16)
                tint = {1:accent,3:metal,5:edge,7:accent,9:dark,11:accent,13:led}.get(band,rubber)
                self.face([verts[int(t[0])-1] for t in f],tint)
        # Small raised ID bars are shared by all the industrial designs.
        for x in (-.08,-.035,.01):
            self.panel((length*x,0,length*.057),(length*.023,scale*.158,.85),led)

    def original(self, family, length):
        # Six original arcade silhouettes with split shells and floating power cores.
        self.panel((-6,0,-6),(6,5,15),dark,.26)
        self.panel((-7,0,-11),(6.2,5.4,1.4),accent,.26)
        self.panel((0,0,1),(length*.7,6,6),dark)
        if family == 0:
            self.panel((-8,0,3),(length*.62,9,11),metal,.36,.5)
            self.panel((14,0,4),(27,7,7),edge,-.3)
            self.panel((7,0,8),(22,5,2),accent)
        elif family == 1:
            for s in [-1,1]:
                self.panel((3,s*3,4),(length*.88,3,6),metal,-.85,.6)
                self.panel((4,s*4,4),(length*.5,1.4,2),accent,-.85)
            self.panel((-16,0,2),(10,8,11),dark,.6)
        elif family == 2:
            for i in range(5):
                self.panel((-19+i*10,0,3),(8,12,15-i),edge if i%2 else metal,.12,.5)
            self.panel((1,0,-4),(43,9,2.5),accent)
        elif family == 3:
            self.panel((-12,0,3),(33,8,8),edge,-.6,.6)
            for s in [-1,1]:
                self.panel((19,0,2+4*s),(30,4,3),metal,s*.8)
            self.panel((21,0,2),(20,2,1.6),led)
        elif family == 4:
            self.panel((1,0,3),(length,7,7),metal,.5,.7)
            self.panel((4,0,7),(17,5,2),edge)
            self.panel((-9,0,5),(5,8,8),accent,.35)
        else:
            self.panel((-5,0,3),(16,9,12),metal,0,.8)
            self.panel((8,0,3),(12,5,3),led)
            self.panel((15,0,3),(4,8,10),edge,-.2)
        for i in range(3):
            self.panel((-9+i*3,0,3),(1.6,12.3 if family==2 else 9.3,4),led if i==2 else accent,.35)

    def save(self,name):
        existing = load(name)
        if existing:
            return existing
        dm = u.DynamicMesh()
        buffers = prop(u.GeometryScriptSimpleMeshBuffers(), vertices=self.positions, normals=self.normals,
                       vertex_colors=self.colors,triangles=self.faces,
                       uv0=[u.Vector2D(p.x*.02,p.z*.02+p.y*.005) for p in self.positions])
        u.GeometryScript_MeshEdits.append_buffers_to_mesh(dm,buffers)
        options = prop(u.GeometryScriptCreateNewStaticMeshAssetOptions(),enable_collision=False,
                       enable_recompute_tangents=True)
        obj, result = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm,folder+"/"+name,options)
        assert obj, (name,result)
        obj.set_material(0,material)
        assert assets.save_loaded_asset(obj)
        return obj


def gloves():
    shape = Shape()
    shape.panel((-15,3,-15),(16,8,9),dark,.75,.6)
    shape.panel((-12,3,-12),(7,8.6,5),metal,.6)
    shape.panel((-12,3,-11),(2,9,5),accent,.6)
    shape.panel((-8,2,-7),(8,7,8),rubber,.3,.6)
    for i in range(4):
        shape.panel((-5,1,-4.8-i*1.6),(4,8,1.5),dark,.1,.65)
    shape.panel((-8,-1.8,-4),(6,3,3),rubber,1,.55)
    return shape.save('SM_Gloves')


# Four distinct trade-offs per family. Prices are independent of combat stats.
rows = [
    ("V", "adp-", "Relay Forge Harbor Atlas", 56, 25,30,.120, .36),
    ("W", "hmn-", "Rush Drift Alto Volt", 46, 17,42,.075, .83),
    ("T", "glr-", "Anvil Crux Bastion Forge-X", 55, 36,15,.205, .48),
    ("P", "efq-", "Halo Zenith Prism Orbit", 62, 50,10,.390, .08),
    ("S", "bci-", "Ember Flint Arc Echo", 30, 20,18,.130, .49),
    ("N", "jko-", "Flux Vela Ion Pulsar", 32, 34,10,.245, .28)]
items=[]
for family,(key, letters, names, length, power, cap, step, spread) in enumerate(rows):
    for index, letter in enumerate(letters):
        code = key + f"{index+1:02}"
        shape = Shape()
        if letter == '-':
            shape.original(family,length)
        else:
            shape.obj(letter,length)
        model = shape.save("SM_"+code)
        row = prop(u.D2Item(), code=code,title=names.split()[index],family=family,
                   price=0 if code in ('V01','S01') else [1000,900,1000,1200][index],
                   power=power,capacity=cap+[0,4,-3,2][index],interval=step*[1,1.09,.96,1.04][index],
                   spread=spread*[1,1.07,1.12,.90][index],model=model)
        items.append(row)
        u.log_warning(f"DOCK_ITEM {code} {letter} {len(shape.faces)}")
factory = u.DataAssetFactory()
klass = u.load_class(None, "/Script/MyProject.D2Catalog")
prop(factory,data_asset_class=klass)
catalog = load("DA_Dock") or tools.create_asset("DA_Dock",folder,klass,factory)
prop(catalog,items=items,gloves=gloves())
assert assets.save_loaded_asset(catalog,False)
u.log_warning("DOCK_COMPLETE 24")
