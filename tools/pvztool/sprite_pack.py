from pathlib import Path
import argparse,hashlib,json,struct,zlib
MAGIC=b'PVZPNG1\0';ENTRY=struct.Struct('<QIIHHI')
def path_hash(path):
 h=14695981039346656037
 for b in path.encode('utf-8'):h=((h^b)*1099511628211)&0xffffffffffffffff
 return h

def pack(data,remove=False):
 data=Path(data).resolve()
 # 修正资源已并入正式路径，分页不再有 fixes/ 这一层，直接收全部 __part 页。
 pages=sorted(p for p in data.rglob('*__part*.png') if p.is_file())
 out=data/'sprite_pages.pak'
 if out.exists():raise FileExistsError(out)
 rows=[];seen=set();shared={};manifest={};total=0
 with out.with_suffix('.pak.tmp').open('w+b') as f:
  f.write(bytes(16+len(pages)*ENTRY.size))
  for p in pages:
   rel=p.relative_to(data).as_posix();key=path_hash(rel)
   if key in seen:raise ValueError('Path hash collision: '+rel)
   seen.add(key);b=p.read_bytes();total+=len(b)
   if b[:8]!=b'\x89PNG\r\n\x1a\n':raise ValueError(p)
   w,h=struct.unpack('>II',b[16:24]);assert 0<w<=2048 and 0<h<=2048
   digest=hashlib.sha256(b).digest()
   if digest not in shared:
    offset=f.tell();f.write(b);shared[digest]=(offset,len(b),zlib.crc32(b))
   offset,length,crc=shared[digest]
   if f.tell()>=0x7fffffff:raise ValueError('Pack exceeds supported seek range')
   rows.append((key,offset,length,w,h,crc));manifest[rel]=[key,offset,length,w,h,crc]
  index=b''.join(ENTRY.pack(*r) for r in sorted(rows))
  f.seek(0);f.write(struct.pack('<8sII',MAGIC,len(rows),zlib.crc32(index)));f.write(index)
 out.with_suffix('.pak.tmp').rename(out)
 (data/'DATA_PACK_VERSION.txt').write_text('PVZH animation data pack v3: indexed PNG page container v1\n')
 # Verify every stored payload before removing its loose counterpart.
 with out.open('rb') as f:
  for p in pages:
   row=manifest[p.relative_to(data).as_posix()];f.seek(row[1]);b=f.read(row[2])
   assert zlib.crc32(b)==row[-1] and b==p.read_bytes()
 if remove:
  for p in pages:p.unlink()
 report={'pages':len(rows),'unique_payloads':len(shared),'loose_bytes':total,'pack_bytes':out.stat().st_size,'entries':manifest}
 (data.parent/'packed-pages.json').write_text(json.dumps(report,indent=2))
 print('PACK',len(rows),'pages into',out.stat().st_size,'bytes; dedup saved',total-out.stat().st_size,flush=True)
 return report

def main():
 a=argparse.ArgumentParser(description='Pack PNG pages without changing image data or runtime paths')
 a.add_argument('--data-dir',type=Path,required=True);a.add_argument('--remove-pages',action='store_true')
 args=a.parse_args()
 pack(args.data_dir,args.remove_pages)
if __name__=='__main__':main()
