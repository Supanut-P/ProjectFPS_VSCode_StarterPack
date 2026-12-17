"""Import the reviewed full Blender export in the disposable UE project."""
import runpy
from pathlib import Path
runpy.run_path(str(Path(__file__).with_name("Dawn-Detail.py")),init_globals={"stage":"full"})
