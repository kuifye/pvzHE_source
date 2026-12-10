import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pck_tool import Pck
PCK = r"Q:/pvzHE_psv/PVZ_Hybrid/植物大战僵尸杂交重制版/植物大战僵尸杂交版发布版0.30.0.Csharp.pck"
p = Pck(PCK)
e = p.find("addons/AdobeAnimateEditor/GeneratedAtlas/AdobeAnimateGlobalAtlasManifest.tres")
raw = p.read(e)
open("Q:/pvzHE_psv/work/_atlas_manifest.tres", "wb").write(raw)
print("saved", len(raw), "bytes; first16:", raw[:16])
p.close()
