"""Headless integration audit using production navigation, unlocks, saves and achievements.

Scene rendering, audio and live survival-world creation are replaced by adapters;
this does not build or run the game and does not access installed user saves.
"""
from pathlib import Path
import argparse,json,os,subprocess,tempfile
r=Path(__file__).resolve().parents[2]
p=argparse.ArgumentParser(description=__doc__);p.add_argument('--report',type=Path);args=p.parse_args()
incs=['-I'+os.environ.get('PVZ_PC_INCLUDE',str(r.parent/'pvzpsv-pc/include')),'-I'+str(r/'native/src'),'-I'+str(r/'native/generated/animate')]+['-I'+str(r/'native/src'/x) for x in ['battle','animation','scenes','platform','rendering','gameplay','debug','zen','audio']]
with tempfile.TemporaryDirectory(prefix='pvz-progression-audit-') as td:
 out=Path(td);data=out/'data';data.mkdir()
 flags=[os.environ.get('CC','gcc'),'-std=gnu11','-ffunction-sections','-fdata-sections','-DPROFILE_ROOT="'+str(data)+'"',*incs]
 subprocess.run([*flags,'-c',str(r/'native/src/app.c'),'-o',str(out/'app.o')],check=True)
 subprocess.run([os.environ.get('OBJCOPY','objcopy'),'--weaken-symbol=app_goto',str(out/'app.o')],check=True)
 sources=['gameplay/shop_rules.c','gameplay/plant_sources.c','battle/battle_map.c','gameplay/rain_rules.c','gameplay/conveyor_rules.c','gameplay/challenge_wave.c','profile.c','achievements.c']
 subprocess.run([*flags,str(out/'app.o'),str(r/'native/pc/progression_audit.c'),*[str(r/'native/src'/s) for s in sources],'-Wl,--gc-sections','-lm','-o',str(out/'audit')],check=True)
 result=subprocess.run([str(out/'audit')],check=True,capture_output=True,text=True);text=result.stdout
 assert 'PASS_COMPLETE_AND_RELOAD' in text
 assert not any(line.startswith('BROKEN') for line in text.splitlines()),text
 rows={'adventure':[],'modes':[],'excluded_modes':[],'plants':[]}
 for line in text.splitlines():
  v=line.split()
  if not v:continue
  if v[0]=='LEVEL':rows['adventure'].append({'index':int(v[1]),'id':v[2],'rewards':v[3:]})
  elif v[0]=='MODE':rows['modes'].append({'tab':int(v[1]),'index':int(v[2]),'id':v[3]})
  elif v[0]=='EXCLUDE':rows['excluded_modes'].append({'tab':int(v[1]),'index':int(v[2]),'id':v[3]})
  elif v[0]=='PLANT':rows['plants'].append({'id':v[1],'registered':bool(int(v[2])),'obtainable':bool(int(v[3])),'unlocked_after_completion':bool(int(v[4])),'name':' '.join(v[5:])})
 assert all(p['unlocked_after_completion'] for p in rows['plants'] if p['obtainable'])
 if args.report:
  dest=args.report;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_text(text,encoding='utf-8');dest.with_suffix('.json').write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf-8')
  md=['# 当前进度与成就审计（自动生成）','',f"主线逐关：{len(rows['adventure'])}；正常可达模式关：{len(rows['modes'])}；排除的模式关：{len(rows['excluded_modes'])}。",f"可正常获得的植物：{sum(p['obtainable'] for p in rows['plants'])}。",'', '检查使用生产逻辑，场景显示、音频和生存战斗世界使用测试适配器；未验证真机战斗。','', '全部纳入关卡的入口、前置解锁、奖励归属、逐关保存重读以及金向日葵最终达成都通过。两项无尽成就检查阈值前后及保存重读。','', '## 主线与奖励','', '|序号|关卡 ID|首次奖励|','|---|---|---|']
  md += [f"|{p['index']+1}|{p['id']}|{', '.join(p['rewards']) or '金币／无植物奖励'}|" for p in rows['adventure']]
  md += ['', '## 排除的模式关卡','', '|页签|关卡 ID|','|---|---|']+[f"|{p['tab']}|{p['id']}|" for p in rows['excluded_modes']]
  md += ['', '## 不纳入植物收藏统计的植物','', '|植物|内部 ID|','|---|---|']+[f"|{p['name']}|{p['id']}|" for p in rows['plants'] if not p['obtainable']]
  dest.with_suffix('.md').write_text('\n'.join(md)+'\n',encoding='utf-8')
 print(f"PASS: {len(rows['adventure'])} adventure levels, {len(rows['modes'])} eligible modes; progression/rewards/save reload/gold/endless achievements")
 if args.report:print(args.report.with_suffix('.md'))
