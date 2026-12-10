from pathlib import Path
import subprocess,tempfile,ctypes,re,ast
R=Path(__file__).resolve().parents[2]
s=(R/'native/src/scenes/scene_almanac.c').read_text();part=s[s.index('typedef struct {const char *text'):s.index('\nstatic int zcount')]
def reference(text):
 rows=[];line=''
 for c in text:
  if c=='\n':
   if line:rows.append(line)
   line='';continue
  if len((line+c).encode())>250:
   rows.append(line);line=''
  line+=c
  if len(line)*1.4*7>303:
   rows.append(line[:-1]);line=c
 if line:rows.append(line)
 return rows
with tempfile.TemporaryDirectory() as t:
 d=Path(t)
 code='''#include <stdlib.h>
#include <string.h>
static unsigned measures;static int drawn;static char output[4096][256];
static float text_width(const char *s,float px){unsigned n=0;measures++;for(;*s;s++)if(((unsigned char)*s&192)!=128)n++;return n*px*7;}
static void draw_text(float x,float y,float px,unsigned color,const char *s){(void)x;(void)y;(void)px;(void)color;strcpy(output[drawn++],s);}
'''+part+'''
int wrap(const char *s){drawn=0;return block_walk(s,0,0,303,0,4096,1.4f,17,0,1);}
unsigned measured(void){return measures;}
const char *line_at(int i){return output[i];}
'''
 (d/'layout.c').write_text(code)
 subprocess.run(['gcc','-shared','-fPIC','-O2',str(d/'layout.c'),'-o',str(d/'layout.so')],check=True)
 lib=ctypes.CDLL(str(d/'layout.so'));lib.wrap.argtypes=[ctypes.c_char_p];lib.line_at.restype=ctypes.c_char_p
 strings=[]
 for row in (R/'native/src/orig/td_almanac_zombies.h').read_text().splitlines():
  if not row.lstrip().startswith('{'):continue
  values=re.findall(r'"(?:\\.|[^"\\])*"',row)
  if len(values)==4:strings.extend(ast.literal_eval(x) for x in values[2:])
 buffers=[ctypes.create_string_buffer(x.encode()) for x in strings]
 for text,buffer in zip(strings,buffers):
  n=lib.wrap(buffer);actual=[lib.line_at(i).decode() for i in range(n)];assert actual==reference(text)
  before=lib.measured();assert lib.wrap(buffer)==n;assert lib.measured()==before
 print('PASS cached layout matches existing wrapping for',len(strings),'description/book strings; no repeat width measurements')
