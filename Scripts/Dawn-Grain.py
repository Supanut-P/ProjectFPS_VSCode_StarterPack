"""Generate a tileable tangent-space normal map in the local Blender art session."""
from pathlib import Path
import struct
import bpy
import numpy as np

out = Path(__file__).resolve().parents[1] / "Saved/DawnFinal"
assert bpy.app.background and Path(bpy.data.filepath).parent == out
n = 2048
rng = np.random.default_rng(704)
# Superimpose a shallow twill on a lightly pebbled coating. Derivatives wrap at edges.
y,x = np.ogrid[:n,:n]
height = rng.normal(0,.044,(n,n)).astype("float32")
height += .078*np.sin((x+y)*np.pi/4)*np.cos((x-y)*np.pi/8)
dx,dy = [np.roll(height,1,axis)-np.roll(height,-1,axis) for axis in (1,0)]
nz = 1 / np.sqrt(1+dx*dx+dy*dy)
bgr = np.stack((nz,dy*nz,dx*nz),axis=2)
pixels = np.rint((bgr+1)*127.5).astype("uint8")
with (out/"T_Dawn_Grain_N.tga").open("xb") as file:
    file.write(struct.pack("<BBBHHBHHHHBB",0,0,2,0,0,0,0,0,n,n,24,32))
    file.write(pixels.tobytes())
