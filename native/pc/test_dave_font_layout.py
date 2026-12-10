"""Production Dave bubble layout with deterministic font metrics (not a visual test)."""
from pathlib import Path
import re, subprocess, tempfile

root = Path(__file__).resolve().parents[2]
tut = (root / "native/src/battle/battle_tutorial.c").read_text()
shop = (root / "native/src/scenes/scene_shop.c").read_text()
clips = (root / "native/src/animation/dave_clips.h").read_text()
defines = "\n".join(line for src in (tut, shop, clips) for line in src.splitlines()
                    if re.match(r"#define (BUBBLE_|TALK_|DAVE_BUBBLE_)", line))
body = tut[tut.index("static float tut_pop_scale("):tut.index("static const DaveClip *tut_clip_for(")]
wrap = shop[shop.index("static int utf8_char_len("):shop.index("static float shop_pop_scale(")]
pre = r"""
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
typedef int vita2d_texture;
static int texture, calls, thin_metrics;
static float last_font;
#define RGBA8(r,g,b,a) 0
static float text_width(const char *s,float px){
 float w=0;for(;*s;s++)if(((unsigned char)*s&0xC0)!=0x80)
  w+=thin_metrics && *s=='i' ? 0.01f : thin_metrics && *s=='W' ? 300.0f :
     (float)(unsigned)(px*7.0f+0.5f);
 return w;
}
static vita2d_texture *png_sprite_texture(const char *p,int n){(void)p;(void)n;return &texture;}
static void vita2d_draw_texture_part_scale(vita2d_texture *t,float x,float y,float a,float b,float w,float h,float sx,float sy){
 (void)t;(void)a;(void)b;(void)h;(void)sy;
 assert(x>=0 && x+w*sx<=960.1f);assert(y>=0 && y<544);
}
static void draw_text(float x,float y,float px,unsigned color,const char *s){
 (void)color;assert(x>=0 && x+text_width(s,px)<960);
 assert(y>=0 && y+7*px<544);last_font=px;calls++;
}
"""
main = r"""
int main(void){
 assert(BUBBLE_TEXT_PX>1.7f && TALK_TEXT_PX>1.6f);
 assert(TALK_BUBBLE_X+TALK_BUBBLE_DX+TALK_BUBBLE_W==479.0f);
 assert(TALK_MAX_LINES*TALK_LINE_H<TALK_BUBBLE_H*110.0f/137.0f);
 assert((TALK_BUBBLE_W-2*TALK_PAD_X)/TALK_TEXT_PX>=(250.0f-40.0f)/1.6f);
 const char *line="但是首先，你必须清理下你的草坪。";
 for(int i=1;i<=100;i++){
  float s=tut_pop_scale(i/100.0f);
  tut_draw_bubble(BUBBLE_X,BUBBLE_Y,text_width(line,BUBBLE_TEXT_PX)+2*BUBBLE_PAD_X,
                  BUBBLE_H,s,line);
 }
 assert(last_font==BUBBLE_TEXT_PX);
 char longline[1024]="";
 for(int i=0;i<80;i++)strcat(longline,"甲");
 tut_draw_bubble(BUBBLE_X,BUBBLE_Y,2000,BUBBLE_H,1.0f,longline);
 assert(last_font<BUBBLE_TEXT_PX);
 char lines[TALK_MAX_LINES][128];int n=0;
 shop_wrap_text(longline,lines,&n);
 assert(n==TALK_MAX_LINES);
 for(int i=0;i<n;i++)assert(text_width(lines[i],TALK_TEXT_PX)<=TALK_BUBBLE_W-2*TALK_PAD_X);
 assert(strstr(lines[n-1],"..."));
 /* Tiny glyphs can exhaust bytes before pixels: exercise a 125-byte last line. */
 thin_metrics=1;longline[0]=0;
 for(int i=0;i<58;i++)strcat(longline,"甲");
 for(int i=0;i<122;i++)strcat(longline,"i");
 strcat(longline,"W");
 shop_wrap_text(longline,lines,&n);
 assert(n==4 && strstr(lines[3],"...") && strlen(lines[3])<=127);
 for(int i=0;i<n;i++)assert(text_width(lines[i],TALK_TEXT_PX)<=TALK_BUBBLE_W-2*TALK_PAD_X);
 puts("PASS Dave tutorial/gift font, screen/pop bounds, shop tail anchor, four-line height, UTF-8 ellipsis");
}
"""
with tempfile.TemporaryDirectory() as td:
    td = Path(td)
    source = td / "test.c"
    source.write_text(pre + defines + "\n" + body + wrap + main)
    subprocess.run(["cc", "-std=c11", "-fsanitize=address,undefined", str(source), "-lm", "-o", str(td / "test")], check=True)
    subprocess.run([str(td / "test")], check=True)
