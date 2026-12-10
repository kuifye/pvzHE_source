from pathlib import Path
import json,struct,subprocess
R=Path(__file__).resolve().parents[2];base=R/'vpk/test-20261115-compact';entries=json.loads((base/'packed-pages.json').read_text())['entries'];f=(base/'PVZH/sprite_pages.pak').open('rb')
def alloc(w,h,color,new):
 n=((w+7)//8*8)*h;rgba=(n*4+262143)//262144*262144;p8=(n+262143)//262144*262144+262144
 return p8 if color==3 and (p8<rgba if new else w*h>=262144) else rgba
sets=[('LilyPad idle','plants_anim/LilyPad/Idle',1),('Cattail idle','plants_anim/CatTail/Idle',19),('Cattail fire','plants_anim/CatTail/Fire',16),('Sun hypno idle','plants_anim/HypnoShroomSun/Idle',20),('Normal walk1','zombies/ZombieNormal/ZombieNormal_Walk1',47),('Football body','zombies/ZombieFootball/ZombieFootball_Walk',30),('Football helmet','zombies/ZombieFootball/ZombieFootball_Walk__armor_helmet_stage0',30),('Giant walk','zombies/ZombieGargantuar/ZombieGargantuar_Walk',49),('Duck walk','zombies/ZombieDuck/ZombieDuck_Walk',47)]
rows=[]
for label,stem,frames in sets:
 old=new=0;missing=[];colors=set()
 for page in range((frames+3)//4):
  rel='assets/game/'+stem+'__part%03d.png'%page
  if rel not in entries:missing.append(rel);continue
  row=entries[rel];f.seek(row[1]);b=f.read(26);w,h=struct.unpack('>II',b[16:24]);color=b[25];colors.add(color);old+=alloc(w,h,color,False);new+=alloc(w,h,color,True)
 rows.append({'clip':label,'pages':(frames+3)//4,'format':sorted(colors),'before':old,'after':new,'missing':missing})
for kind in ['shield','armor_screendoor','shield_front']:
 old=new=0
 for page in range(12):
  path='assets/game/zombies/screendoor/Walk1__'+kind+'__part%03d.png'%page
  b=subprocess.check_output(['git','-C',str(R),'show','HEAD:'+path]);w,h=struct.unpack('>II',b[16:24]);old+=alloc(w,h,b[25],False);new+=alloc(w,h,b[25],True)
 rows.append({'clip':'Door '+kind,'pages':12,'format':[6],'before':old,'after':new,'missing':[]})
out={'scope':'Offline cycle union estimate from existing compact pack plus last released door pages. Excludes mowers, particles, UI, retired textures and runtime action transitions. Not current residency or device timing.','rows':rows,'total_before':sum(r['before'] for r in rows),'total_after':sum(r['after'] for r in rows)}
(R/'work/render-regressions-20261121').mkdir(parents=True,exist_ok=True)
(R/'work/render-regressions-20261121/scene-budget.json').write_text(json.dumps(out,indent=2))
for row in rows:print(row['clip'], 'pages',row['pages'],'type',row['format'],'MiB %.2f -> %.2f'%(row['before']/2**20,row['after']/2**20),'missing',len(row['missing']))
print('TOTAL MiB %.2f -> %.2f'%(out['total_before']/2**20,out['total_after']/2**20))
