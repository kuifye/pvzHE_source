from pathlib import Path
import ast,hashlib,tempfile,re,shutil
from PIL import Image
R=Path(__file__).resolve().parents[2]
s=(R/"native/package_data.py").read_text();tree=ast.parse(s)
node=next(n for n in tree.body if isinstance(n,ast.FunctionDef) and n.name=="copy_prebaked_page")
ns=dict(re=re,shutil=shutil,Image=Image);exec(compile(ast.Module(body=[node],type_ignores=[]),"package_data.py","exec"),ns)
with tempfile.TemporaryDirectory() as d:
 root=Path(d);src=root/"ZombieLadder_LadderEat__armor_ladder_stage2__part002.png";dst=root/"out.png"
 Image.new("RGBA",(596,169),(11,22,33,255)).save(src)
 assert ns['copy_prebaked_page'](src,dst) and src.read_bytes()==dst.read_bytes()
 assert not ns['copy_prebaked_page'](root/"full.png",dst)
 bad=root/"body__part000__part001.png";shutil.copyfile(src,bad)
 try:ns['copy_prebaked_page'](bad,dst)
 except ValueError:pass
 else:raise AssertionError("nested page accepted")
 Image.new("RGBA",(2049,1)).save(src)
 try:ns['copy_prebaked_page'](src,dst)
 except ValueError:pass
 else:raise AssertionError("oversized page accepted")
assert s.index("if copy_prebaked_page(path,destination):")<s.index("    if frames:\n        cell = body_cell")
print("PASS production packager preserves prebaked armor-page bytes, avoids full-clip resplitting, rejects nested/oversized pages and retains strip path")
