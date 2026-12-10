"""Move an audited compact release's embedded game assets to its data pack."""
from pathlib import Path
import argparse,hashlib,json,shutil,zipfile,zlib
from pvztool.sprite_pack import pack

def externalize(source,output,vpk):
 source=Path(source).resolve();output=Path(output).resolve();vpk=Path(vpk).resolve()
 if output.exists():raise FileExistsError(output)
 if source==output or source in output.parents or output in source.parents:raise ValueError('Output must be separate')
 if not vpk.is_file():raise FileNotFoundError(vpk)
 with zipfile.ZipFile(vpk) as shell:
  assert shell.testzip() is None
  if any(i.filename.startswith('assets/') for i in shell.infolist()):raise ValueError('New VPK still embeds game assets')
  if vpk.stat().st_size>=50*1024*1024:raise ValueError('VPK exceeds 50 MiB')
 output.mkdir(parents=True);data=output/'PVZH';shutil.copytree(source/'PVZH',data)
 manifest=json.loads((source/'packed-pages.json').read_text())['entries']
 with (data/'sprite_pages.pak').open('rb') as f:
  for name,row in manifest.items():
   p=data/name
   if data not in p.resolve().parents:raise ValueError('Invalid page path')
   f.seek(row[1]);b=f.read(row[2]);assert zlib.crc32(b)==row[-1]
   p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(b)
 (data/'sprite_pages.pak').unlink()
 moved=0;size=0
 with zipfile.ZipFile(source/'pvzhyb.vpk') as old:
  for i in old.infolist():
   if not i.filename.startswith('assets/') or i.is_dir():continue
   target=data/i.filename
   if data not in target.resolve().parents:raise ValueError('Invalid asset path')
   b=old.read(i)
   if target.exists() and target.read_bytes()!=b:raise ValueError('Conflicting embedded/external asset: '+i.filename)
   target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(b);moved+=1;size+=len(b)
 report=pack(data,True)
 shutil.copyfile(vpk,output/'pvzhyb.vpk')
 for name in ('source-reference-audit.json','animation-audio-audit.json'):
  shutil.copyfile(source/name,output/name)
 summary={'source':str(source),'moved_game_asset_files':moved,'moved_game_asset_bytes':size,'packed_pages':report['pages'],'vpk_bytes':vpk.stat().st_size,'data_bytes':sum(p.stat().st_size for p in data.rglob('*') if p.is_file())}
 (output/'external-release.json').write_text(json.dumps(summary,indent=2));print(json.dumps(summary,indent=2),flush=True)
 return summary

def main():
 a=argparse.ArgumentParser(description=__doc__);a.add_argument('--source',type=Path,required=True);a.add_argument('--output',type=Path,required=True);a.add_argument('--vpk',type=Path,required=True);args=a.parse_args()
 externalize(args.source,args.output,args.vpk)
if __name__=='__main__':main()
