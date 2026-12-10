"""Generate candidate runtime action profiles from reviewed extracted pages."""
import argparse,json,re
from pathlib import Path

# 攻击烘焙产出的剪辑名不统一：
#   射手 -> Fire     （帧事件命令 fire）
#   近战/范围 AOE（忧郁菇、地刺、窝瓜忧郁菇等）-> Attack（帧事件命令 attack）
# 以前只认 Fire，导致 ButterGloomShroom 这类只有 Attack 剪辑的植物
# 永远拿不到动作，运行时一直播待机帧。
#
# 注意 kind 是「运行时用哪个事件来问动画」，不是剪辑名：
#   battle_plants.c 里吐雾/近战分支问的是 PLANT_VISUAL_FIRE，
#   而 PLANT_VISUAL_ATTACK 目前只对 Gloompult 硬编码。
# 所以只有 Attack 剪辑的植物要把同一条登记到两个 kind 上，两条路径才都能命中。
CLIPS=(('Fire','fire','PLANT_VISUAL_FIRE'),('Attack','attack','PLANT_VISUAL_ATTACK'))

def main():
    ap=argparse.ArgumentParser();ap.add_argument('--catalog',type=Path,required=True);ap.add_argument('--definitions',type=Path,required=True);ap.add_argument('--idle-catalog',type=Path,required=True);ap.add_argument('--output',type=Path,required=True);args=ap.parse_args()
    names=set(re.findall(r'\{\s*"(Plant\w+)"',args.definitions.read_text(encoding='utf8')))
    idle=set(re.findall(r'\{\s*"(Plant\w+)"',args.idle_catalog.read_text(encoding='utf8')))
    result=[]
    for row in json.loads(args.catalog.read_text(encoding='utf8')):
        name='Plant'+row['name']
        if name not in names or name not in idle or name in ('PlantGloompult','PlantPeaShooterSingle'): continue
        # 同一株只用一条：有 Fire 就用 Fire，没有才退到 Attack，避免同时登记两个射击动作
        for clip_name,command,kind in CLIPS:
            hit=None
            for clip in row['clips']:
                events=clip['events']
                if clip['clip']!=clip_name or len(events)!=1 or events[0]['command']!=command: continue
                hit=clip;break
            if hit:
                result.append((name,row['name'],clip_name,kind,hit['frames'],hit['events'][0]['frame'],hit['fps']))
                if clip_name=='Attack':
                    result.append((name,row['name'],clip_name,'PLANT_VISUAL_FIRE',hit['frames'],hit['events'][0]['frame'],hit['fps']))
                break
    lines=['/* Generated candidate profiles: source FPS; component time scales pending. */']
    for name,folder,clip,kind,frames,event,fps in sorted(result):
        lines.append('    {"%s", "plants_anim/%s/%s.png", %s, %d, %d, %.6ff},' % (name,folder,clip,kind,frames,event,fps))
    args.output.write_text('\n'.join(lines)+'\n',encoding='utf8')
    fire=sum(1 for r in result if r[2]=='Fire');attack=sum(1 for r in result if r[2]=='Attack')
    print('generated',len(result),'profiles (Fire=%d Attack=%d)'%(fire,attack))
if __name__=='__main__': main()
