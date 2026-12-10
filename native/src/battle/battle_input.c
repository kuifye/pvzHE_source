#include "battle_input.h"
#include "battle_geometry.h"
#include "battle_render.h"
#include "battle_common.h"
#include "battle_hammer.h"  /* v181 锤僵尸：锤子每帧跟随指针 */
#include "battle_vase.h"    /* v183 砸罐子：指针点罐起锤 */
#include "audio_sfx.h"   /* v143 Shovel / ShovelDeny */
#include "battle_tutorial.h"  /* v224：1-5 戴夫铲子教程 */
/* v142：胜利瞬间的掉落物全收挪到了 battle.c 的胜利入口，这里不再依赖
 * battle_world.h（掉落物的飞行推进仍由 battle_tick 的 update_pickups 负责）。 */

/* 屏幕点 -> (行,列)。真正的换算在 battle_geometry.h 的 grid_cell_at_screen()，
 * 动作层（选炮的炮身矩形兜底）也要用同一份公式，这里只保留入参类型转换。 */
static int hit_cell(Game *world, int sx, int sy, int *pr, int *pc) {
	return grid_cell_at_screen(world, sx, sy, pr, pc);
}
/* ---- v143 铲子：拿/放音效 + 拖选手势 --------------------------------
 * 原作 ShovelManager.PickShovel(open) 拿起播 "Shovel"、收起播
 * "ShovelDeny"；挖到植物那一下由 battle_actions_dig() 播 "ShovelDig"。
 * 所有收回铲子的路径（再点按钮 / ○ / 选卡 / 挖完）都走 shovel_drop()，
 * 免得各处各写一份、声音漏掉或叠在一起。 */
static void shovel_pickup(Game *w) {
	if (!w->shovel) audio_sfx_play("Shovel");
	w->shovel = 1;
    w->shovel_hold_t=0;w->shovel_inner=w->shovel_air=0;
	battle_tutorial_shovel_taken();   /* v224：PICKUP -> DIG（原作 PickUpTool） */
	w->shovel_drag = 0;
	w->shovel_drag_dug = 0;
}
static void shovel_drop(Game *w, int sound) {
	if (w->shovel && sound) audio_sfx_play("ShovelDeny");
	w->shovel = 0;
    w->shovel_hold_t=0;w->shovel_inner=w->shovel_air=0;
	battle_tutorial_shovel_dropped();  /* v224：DIG 放下铲子退回 PICKUP */
	w->shovel_drag = 0;
	w->shovel_drag_dug = 0;
}
/* v229：战斗内「UI / 菜单级」点击的反馈音，与 v225 主菜单同一声 ButtonPress。
 *
 * 维护者 2026-11-12 补完 v225 时问到「战斗内暂停菜单按钮音」。核对后确认：
 * 本移植**没有**独立的战斗暂停面板 —— START 直接退出关卡、□ 直接重开，
 * HUD 上只有阳光栏 / 卡槽 / 铲子，没有 MENU 按钮贴图或 ST_PAUSE 状态。
 * 所以这里把「菜单级操作」全部接上，而不是凭空造一个面板。
 *
 * 只在这些明确分支调用，草坪上的种植 / 收阳光 / 挥锤 / 砸罐 / 挖植物一律
 * 不叠按钮音（各有自己的 gameplay 音效）；铲子按钮也保留 v143 的
 * Shovel / ShovelDeny 专属音，不重复。main.c 的全局 UI 点击音仍排除
 * SCENE_BATTLE，因此同一帧不会双响。
 *
 * 必须用 carry：START 退出 / 结算确认会经 app_goto() ->
 * audio_sfx_stop_all()，普通音效刚入队还没被混音线程消费就被同帧清空
 * （v225 主菜单按钮「点了没声音」的同一个根因）。同名 50ms 冷却去重。 */
static void battle_ui_button_click(void) {
	audio_sfx_play_carry("ButtonPress");
}
/* 返回 0 = 没点到可用卡（这一下继续交给草坪 / 收掉落物处理）；
 *       1 = 拿起（或换到另一张），调用方进入拖放；
 *       2 = 再点已选中的同一张 = 取消选取，这一下被消费掉。 */
static int tap_card(Game *world,int sx, int sy) {
	/* 布局常量 CARD_* 与 battle_render.c 共用（见 battle_render.h）。
	 * v115：传送带 14 张卡在 x=405..910 里均分，相邻会轻微叠边；绘制是
	 * 序号升序（右边压左边），所以命中要**从右往左**找，重叠区归上层的卡。
	 * 普通模式竖排不重叠，倒序遍历结果完全等价。 */
	for (int i = world->seed_count; i >= 1; i--) {
		if (battle_card_hit(world,i,(float)sx,(float)sy)) {
			/* v229：卡槽是战斗 HUD 上唯一的按钮区。放在命中分支入口，
			 * 拿起 / 取消 / 阳光不足点不动这三种情况都有一声反馈，
			 * 与主菜单「尚未开放」也响的口径一致。 */
			battle_ui_button_click();
			const Seed *sd = &world->seeds[i];
			/* v140：再点一次已选中的同一张卡 = 放下（原作右键取消）。
			 * 判定必须排在阳光/冷却检查之前：种完一株后这张卡常常正好
			 * 变得买不起或进了冷却，若先判置灰就永远点不动、取消不了。 */
			if (world->card_focus && !world->selected_packet &&
			    world->selected == i - 1) {
				battle_actions_clear_focus(world);
				return 2;
			}
			/* 选卡即取消铲子（原作同语义）：不论买不买得起，只要点到植物卡，
			 * 就不该再走「铲植物」分支。必须放在买得起判定之前。 */
			shovel_drop(world, 1);
			/* v114 阳光不足 / 冷却中：卡已置灰，点它不应拿起（与原作一致，
			 * 玩家能通过灰色一眼看出「现在种不了」，点了也无反应）。
			 * 但这一下已经被上行的 shovel_drop 消费掉，不再往下走铲植物。 */
			if (world->sun < (float)sd->cost || sd->cd > 0) return 0;
			world->selected = i - 1;
            world->selected_packet = 0;
			world->card_focus = 1;   /* 23:6x 点卡即拿起（焦点），种下才放开 */
			/* v91：换卡 = 放弃加农炮瞄准（原作右键/切工具同语义） */
			world->cannon_armed = 0;
			world->cannon_armed_slot = 0;
			return 1;
		}
	}
	return 0;
}
/* 点在屏幕某处的掉落物：阳光 → 金币 → 临时卡。命中即消费这一下点击。 */
static int collect_at(BattleActions *a, int sx, int sy) {
	if (battle_actions_collect_sun_point(a, sx, sy)) return 1;
	if (battle_actions_collect_coin_point(a, sx, sy)) return 1;
	return battle_actions_collect_packet_point(a, sx, sy);
}
static int shovel_hit_cell(Game *w,int sx,int sy,int *row,int *col){
    for(int r=0;r<w->rows;r++)for(int c=0;c<COLS;c++){
        if(!w->plants[r][c][TD_SLOT_AIR].used)continue;
        float cx=terrain_cell_cx(r,c),bottom=cell_bottom(r)+S(roof_dy_col(w,c)+terrain_dy_cell(r,c));
        if(fabsf(sx-cx)<=S(CELL_W*0.5f)&&sy>=bottom-S(130.0f)&&sy<bottom-S(55.0f)){
            *row=r;*col=c;w->shovel_air=1;return 1;
        }
    }
    w->shovel_air=0;return hit_cell(w,sx,sy,row,col);
}

int battle_input_update(Game *world,const TowerDefenseLevelConfig *level,float dt,const BattleInputFrame *frame,int *hp_mult,const BattleInputServices *services) {
    BattleActions actions={world,level,&services->rules};
	/* v224：第一章 1-5 开场的戴夫铲子教程对话。对话期间这一帧直接返回
	 * 「不推进」：点击既不漏给下面的铲子/卡槽判定，世界也不前进 ——
	 * 原作这四句是 cutscene（CutScene.cpp:1600），僵尸不会趁说话摸上来。 */
	if (world->state == ST_PLAY && battle_tutorial_dialog_active()) {
		if (frame->tap ||
		    (frame->pressed & (services->buttons->cross | services->buttons->circle |
		                       services->buttons->start))) {
			battle_ui_button_click();   /* v229：戴夫对话翻页 = UI 按钮 */
			battle_tutorial_tap();
		}
		return BATTLE_RUNNING;
	}
	if (world->state == ST_PLAY) {
		/* v134：把指针位置带给渲染层画半透明种植影子。按住时以按住点为准；
		 * PC 鼠标没按下也实时更新；纯手柄则由渲染层退回 cursor_row/col。 */
		world->pointer_valid = frame->pointer_valid;
		world->pointer_x = frame->pointer_x;
		world->pointer_y = frame->pointer_y;
		/* v181：锤僵尸关里，锤子每帧跟随指针（原作 _Input 无条件更新）。
		 * 与「挥锤中定身」的旧逻辑不同，这里按下后锤子依旧跟着手指走。 */
		if (world->hammer_mode && frame->pointer_valid)
			hammer_aim(world, (float)frame->pointer_x, (float)frame->pointer_y);
		if (frame->holding) {
			world->pointer_x = frame->hold_x;
			world->pointer_y = frame->hold_y;
			world->pointer_valid = 1;
		} else if (frame->tap) {
			world->pointer_x = frame->tap_x;
			world->pointer_y = frame->tap_y;
			world->pointer_valid = 1;
		}
		/* [CHEAT] 血量倍率在面板里改了以后，对场上已有植物立即生效
		 * （否则改完还得重新种一遍才看得到效果，调试很别扭）。
		 * 扣血只发生在僵尸啃食那一处，血量比例保持不变即可。 */
		{
			int m = services->rules.cheat_hp_multiplier();
			if (m != (*hp_mult)) {
				(*hp_mult) = m;
				for (int br = 0; br < ROWS; br++)
					for (int bc = 0; bc < COLS; bc++)
						for (int bs = 0; bs < TD_SLOT_COUNT; bs++) {
							Plant *q = &world->plants[br][bc][bs];
							if (!q->used) continue;
							float base = pdef(q->type)->hitpoints;
							if (base <= 0.0f) continue;
							float ratio = (q->max_hp > 0.0f)
									? q->hp / q->max_hp : 1.0f;
							q->max_hp = base * (float)m;
							q->hp = q->max_hp * ratio;
						}
			}
		}
		if (services->repeat(services->buttons->up))    world->cursor_row = (world->cursor_row + ROWS - 1) % ROWS;
		if (services->repeat(services->buttons->down))  world->cursor_row = (world->cursor_row + 1) % ROWS;
		if (services->repeat(services->buttons->left))  world->cursor_col = (world->cursor_col + COLS - 1) % COLS;
		if (services->repeat(services->buttons->right)) world->cursor_col = (world->cursor_col + 1) % COLS;

        if (frame->pressed & (services->buttons->up | services->buttons->down |
                              services->buttons->left | services->buttons->right))
            world->pointer_valid = 0;

        int dir = !!(frame->pressed & services->buttons->rtrigger) - !!(frame->pressed & services->buttons->ltrigger);
        if (dir) {
            int total = world->seed_count + PACKET_POOL_MAX;
            int pos = world->selected_packet ? world->seed_count + world->selected_packet - 1 :
                      world->card_focus ? world->selected :
                      world->seed_count > 0 ? world->selected - dir : (dir > 0 ? -1 : 0);
            for (int n=0;n<total;n++) {
                pos=(pos+dir+total)%total;
                if(pos>=world->seed_count && !world->packets[pos-world->seed_count].used) continue;
                shovel_drop(world,0);
                battle_actions_cancel_cannon(&actions);
                battle_actions_clear_focus(world);
                if(pos<world->seed_count){world->selected=pos;world->card_focus=1;}
                else world->selected_packet=pos-world->seed_count+1;
                break;
            }
        }
        if ((frame->pressed & services->buttons->square) && world->shovel_owned) {
            battle_actions_clear_focus(world);
            battle_actions_cancel_cannon(&actions);
            if(world->shovel) shovel_drop(world,1); else shovel_pickup(world);
        }
        if (frame->collect_sun) {
            int any=0;
            for(int i=0;i<SUN_POOL_MAX;++i) {
                Sun *sun=&world->suns[i];
                if(sun->used && !sun->flying) {
                    any=1;sun->flying=1;sun->fly_t=0;sun->fly_x0=sun->x;sun->fly_y0=sun->y;
                }
            }
            if(any)audio_sfx_play_pick("Sun",4);
        }

		if (frame->pressed & services->buttons->cross) {
			if (world->shovel) {
					/* 手柄光标仍是点一次铲一次；铲到就收起，不补 deny 音。 */
                world->shovel_drag=2;world->shovel_hold_t=0;
                world->shovel_inner=world->shovel_air=0;
                world->shovel_drag_row=world->cursor_row;world->shovel_drag_col=world->cursor_col;
            } else if (!battle_actions_cannon_tap(&actions, world->cursor_row, world->cursor_col)) {
                if (!battle_actions_cursor(&actions))
                    battle_actions_pick_for_cell(&actions, world->cursor_row, world->cursor_col);
            }
        }
        if (world->cannon_armed && !world->cannon_drag && world->drag_mode != 2) {
            int row = world->cursor_row, col = world->cursor_col;
            world->aim_x = terrain_cell_cx(row, col);
            world->aim_y = cell_shot_y(row) + S(roof_dy_col(world, col) + terrain_dy_cell(row,col));
        }
		if (frame->pressed & services->buttons->circle) {
            if (world->shovel) shovel_drop(world, 1);   /* v143 ○ = 原作右键收铲子 */
            else if (world->cannon_armed) battle_actions_cancel_cannon(&actions);   /* v91 ○ 取消瞄准 */
            /* v140：○ = 原作右键取消。手里拿着卡（含草坪临时卡包）时放下；
             * clear_focus 会一并清 drag_mode，正在拖的那只手也作废。 */
            else if (world->card_focus || world->selected_packet) battle_actions_clear_focus(world);

        }

		/* ---- 触摸：按下 ---- */
		if (frame->tap) {
			int sx = frame->tap_x, sy = frame->tap_y;
			/* v181：锤僵尸关里，触屏按下即挥锤（原作 _Input 的 Press 分支）。
			 * 锤击判定在 hammer_tick 的 HAMMER_HIT_AT 处结算，这里只起锤；
			 * 锤子位置由每帧 hammer_aim 跟随手指，命中即手指当前点。 */
			if (world->hammer_mode) {
				hammer_strike(world, (float)sx, (float)sy, 0);
				world->drag_mode = 0;
			}
			int r = 0, c = 0, on_field = 0;
			int card_res = 0;
			int shovel_was = world->shovel;
			world->drag_mode = 0;   /* 每次按下重新判定这一手是点击还是拖放 */
			world->shovel_drag = 0;
			/* v226：铲子要 1-4 通关才拿到；没解锁时这块热区整个不存在，
			 * 点击照常落到下面的卡槽/草坪判定上（1-1~1-3 那个位置没有按钮）。 */
			if (!world->cannon_armed && world->shovel_owned &&
			    sx >= SHOVEL_BTN_X && sx < SHOVEL_BTN_X + SHOVEL_BTN_W &&
			    sy >= SHOVEL_BTN_Y && sy < SHOVEL_BTN_Y + SHOVEL_BTN_H) {
                world->selected_packet=0;
                world->card_focus=0;
				/* v143：原作 PickShovel(true) 播 "Shovel"，收起播 "ShovelDeny"。
				 * 拿起铲子时同时开启拖选手势，支持「按住铲子按钮直接划到草坪」。 */
				if (world->shovel) {
					shovel_drop(world, 1);
				} else {
					shovel_pickup(world);
					world->shovel_drag = 1;
					world->shovel_drag_row = -1;
					world->shovel_drag_col = -1;
				}
				battle_actions_cancel_cannon(&actions);   /* v91 换工具即取消瞄准 */
			} else if (!world->cannon_armed && (card_res = tap_card(world,sx,sy)) == 1) {
				/* 点卡 = 拿起。按住不放拖到草坪、松手就种下（见 released）。 */
				world->drag_mode = 1;
			} else if (!world->cannon_armed && card_res == 2) {
				/* v140：再点同一张卡 = 取消。这一手既不进拖放，也不往下走
				 * 收阳光 / 种植；clear_focus 已把 drag_mode 清零，松手那帧
				 * 自然什么都不做。 */
			} else if (!world->cannon_armed && world->conveyor_active && sy < 48) {
				/* The top belt remains a non-field UI area. */
			} else if (!world->cannon_armed && shovel_was && world->shovel) {
				/* 铲子：单击挖掉指针所在格的植物，挖完即收（原作挖一次即收）。
				 * 不再开启拖选连铲，避免划过路径把所有植物一次性铲光；
				 * 重复点同一棵 / 点空地都不会再误伤。不收阳光。 */
				if (shovel_hit_cell(world, sx, sy, &r, &c)) {
					world->cursor_row = r;
					world->cursor_col = c;
                    world->shovel_drag=1;world->shovel_hold_t=0;world->shovel_inner=0;
                    /* shovel_hit_cell selected the floating hit region. */
                    world->shovel_drag_row=r;world->shovel_drag_col=c;
				}
			} else if (world->cannon_armed) {
				/* v165 瞄准态：按下只是把准星挪到手指所在格，按下只记录拖动，不开炮。
				 * 真正的开炮留到抬起那一帧（released 的 cannon_drag 分支），这样
				 * 快速点按（按下抬起同格）也只是把准星放好、不会当场炸；再点这门
				 * 炮自身由 cannon_tap_impl 内部判取消。v170：按下也写 aim 像素。 */
				if (hit_cell(world, sx, sy, &r, &c)) {
					world->cursor_row = r;
					world->cursor_col = c;
					world->aim_x = (float)sx;
					world->aim_y = (float)sy;
					cannon_clamp_target(world, &world->aim_x, &world->aim_y);
					world->cannon_drag = 1;
					world->cannon_drag_row = r;
					world->cannon_drag_col = c;
					world->cannon_drag_moved = 0;
				}
			} else {
				on_field = hit_cell(world, sx, sy, &r, &c);
				if (on_field) {
					world->cursor_row = r;
					world->cursor_col = c;
				}
				int consumed = battle_actions_collect_sun_point(&actions, sx, sy);
				/* v183 砸罐子：指针点击要能起锤。原作 HandleVasePressed()
				 * 由罐子自己接输入；之前只有 battle_actions_cursor()（手柄 ✕）
				 * 调 vase_try_break，触摸 / 鼠标这一路完全不砸罐，表现为
				 * 「点了罐子砸不破」。先按罐身可见矩形命中（罐顶伸进上一行），
				 * 再退回格子判定；手里拿着卡时按原作语义不砸。 */
				if (!consumed && !world->card_focus && !world->selected_packet) {
					if (vase_hit_pixel(world, (float)sx, (float)sy)) consumed = 1;
					else if (on_field && vase_try_break(world, r, c)) consumed = 1;
				}
				/* v134 选中保持 + 拖放：手里有卡时按下先不结算，记下起手格，
				 * 等抬起才决定落点：
				 *   抬起仍在起手格 = 原来的「点一下种下」；
				 *   抬到别的格     = 拖放种植（从草坪起手也算拖放）；
				 *   抬起在草坪外   = 什么都不做，卡继续拿在手里。
				 * 种不下时仍按老规矩收阳光 / 选炮，但不 clear_focus。 */
				/* v-next 掉落卡（种子雨/备用物资）：点中即拿起/切换，进入拖放手势，
				 * 与卡原本所在格子无关。短点击 = 准备种植（不立即落种），
				 * 拖放 / 再点目标格才种。 */
				if (!consumed && battle_actions_collect_packet_point(&actions, sx, sy)) {
					if (world->selected_packet > 0) {
						world->drag_mode = 3;
						world->drag_row = on_field ? r : -1;
						world->drag_col = on_field ? c : -1;
						world->drag_just_picked = 1;
						consumed = 1;
					} else {
						world->drag_just_picked = 0;
						consumed = 1;
					}
				}
                if (!consumed && on_field && battle_actions_cannon_tap_at(&actions, sx, sy)) {
					/* 选中了一门已装填的炮：记下起手格，并写 aim 像素（v170 与格子解耦）。
					 * 抬起若在别格 = 拖放发射（走像素）；落回本格 = 保持瞄准等下一击。 */
					world->drag_mode = 2;
					world->drag_row = r;
					world->drag_col = c;
					world->aim_x = (float)sx;
					world->aim_y = (float)sy;
					cannon_clamp_target(world, &world->aim_x, &world->aim_y);
                    consumed = 1;
                }
				if (!consumed && (world->card_focus || world->selected_packet)) {
					world->drag_mode = 3;
					world->drag_row = on_field ? r : -1;
					world->drag_col = on_field ? c : -1;
					world->drag_just_picked = 0;
					consumed = 1;
				}
				if (!consumed) {
					if (collect_at(&actions, sx, sy)) {
						consumed = 1;
				} else if (on_field) {
                    battle_actions_pick_for_cell(&actions, r, c);
                }
                }
			}
		}

		/* 拖放中：准星 / 加农炮跟手预览。铲子已改为「单击挖一棵、挖完即收」，
		 * 拖拽过程不再连铲，避免划过路径把所有植物一次铲光。 */
		if (frame->holding && (world->drag_mode || world->cannon_drag)) {
			int r, c;
			if (hit_cell(world, frame->hold_x, frame->hold_y, &r, &c)) {
				world->cursor_row = r;
				world->cursor_col = c;
				if (world->cannon_drag) {
					if (r != world->cannon_drag_row || c != world->cannon_drag_col)
						world->cannon_drag_moved = 1;
					world->aim_x = (float)frame->hold_x;
					world->aim_y = (float)frame->hold_y;
					cannon_clamp_target(world, &world->aim_x, &world->aim_y);
				}
			}
		}

        if(world->shovel && world->shovel_drag){
            world->shovel_hold_t+=dt;
            world->shovel_inner=world->shovel_hold_t>=0.45f && !world->shovel_air;
            if(world->shovel_drag==2 && !(frame->held&services->buttons->cross)){
                int rr=world->shovel_drag_row,cc=world->shovel_drag_col;
                world->shovel_drag=0;
                if(battle_actions_dig(&actions,rr,cc))shovel_drop(world,0);
            }
        }
		/* ---- 触摸：抬起 ---- */
		if (frame->released) {
			int mode = world->drag_mode;
			world->drag_mode = 0;
			int r = 0, c = 0;
			int on_field = world->shovel&&world->shovel_drag==1?
                shovel_hit_cell(world,frame->rel_x,frame->rel_y,&r,&c):hit_cell(world, frame->rel_x, frame->rel_y, &r, &c);
		/* 铲子手势收尾：仅当从铲子按钮按住划到草坪抬起时，挖落点这一棵
		 * 并收起（挖完即收）。普通「点植物」已在按下那一下完成并收起。 */
		if (world->shovel_drag==1) {
				/* 从铲子按钮按住划到草坪抬起：只挖落点这一棵，挖完即收。 */
                world->shovel_inner=world->shovel_hold_t>=0.45f && !world->shovel_air;
				if (on_field && world->shovel &&
				    battle_actions_dig(&actions, r, c))
					shovel_drop(world, 0);
				world->shovel_drag = 0;
			}
			/* v168：瞄准态的手势收尾：抬手那一点就是落点，立即开炮。v172：草坪外 / 地图外 / 格间 / 掉落物上的抬手一律照常发射。 */
			if (world->cannon_drag || (world->cannon_armed && mode != 2)) {
				world->cannon_drag = 0;
				int dragged = world->cannon_drag_moved ||
				              (on_field && (r != world->cannon_drag_row ||
				                            c != world->cannon_drag_col));
				world->cannon_drag_moved = 0;
				if (world->cannon_armed) {
					/* v172：抬手像素无条件作落点，草坪外 / 地图外由 cannon_clamp_target 夹进草坪矩形。 */
					world->aim_x = (float)frame->rel_x;
					world->aim_y = (float)frame->rel_y;
					cannon_clamp_target(world, &world->aim_x, &world->aim_y);
					/* cursor 写回（其它逻辑仍读 cursor_row/col；取不到格就保留旧值）。 */
					int cr = 0, cc = 0;
					if (grid_cell_at_screen(world, (int)world->aim_x,
					                        (int)world->aim_y, &cr, &cc)) {
						world->cursor_row = cr;
						world->cursor_col = cc;
					}
				/* v171：瞄准态抬手即开炮（拖动手势 / 纯点按一击命中）。
				 * 原作「点炮 -> 点落点」两步即放，不需要第三次确认；
				 * 再点这门炮自身由 cannon_tap_impl 内部判取消，不会误炸炮脚。 */
				world->cannon_pending = 0;
				battle_actions_cannon_tap_px(&actions, world->aim_x, world->aim_y);
				}
			}
			if (mode == 1) {
				/* 从卡槽拖到草坪：松手即种下。 */
				if (on_field && battle_actions_plant(&actions, r, c)) {
					world->cursor_row = r;
					world->cursor_col = c;
				}
			} else if (mode == 3) {
				/* v134：手里有卡时按下再抬起。原格 = 点击种植，别格 = 拖放，
				 * 抬到草坪外 / 种不下都保留选中（不再误取消）。
				 * v-next：但「本次刚拿起/切换的掉落卡」短点击（未移动）只准备种植、
				 * 不立即落种；拖放或已拿卡再操作才真正种下（与卡原本所在格子无关）。 */
				int planted = 0;
				/* v-next：刚拿起/切换的掉落卡，短点击（未移动）只是准备种植，不立即落种；
				 * 拖放（起点非草坪或落点不同格）或已拿卡再操作才真正种下。 */
				int moved;
				if (world->drag_row == -1) moved = on_field;
				else moved = (r != world->drag_row || c != world->drag_col);
				if (world->drag_just_picked && !moved) {
					/* 短点击刚拿起：保留选中，不落种。 */
				} else if (on_field && battle_actions_plant(&actions, r, c)) {
					world->cursor_row = r;
					world->cursor_col = c;
					planted = 1;
				}
				if (!planted) {
					/* 种不下就走无焦点点击的收阳光 / 选炮，但焦点不交出。 */
					if (!collect_at(&actions, frame->rel_x, frame->rel_y) && on_field)
						(void)battle_actions_cannon_tap_at(&actions, frame->rel_x, frame->rel_y);
					world->drag_just_picked = 0;
				}
			} else if (mode == 2 && !on_field) {
				/* v172：选炮那一手拖出草坪 / 地图外松手也照常发射。 */
				world->aim_x = (float)frame->rel_x;
				world->aim_y = (float)frame->rel_y;
				cannon_clamp_target(world, &world->aim_x, &world->aim_y);
				battle_actions_cannon_tap_px(&actions, world->aim_x, world->aim_y);
			} else if (mode == 2 && on_field &&
			           (r != world->drag_row || c != world->drag_col)) {
			/* 按住炮拖到别格松开 = 直接开炮（v170：落点取抬手像素，
			 * 与格子解耦，可落在两格之间；armed=0 选中炮后拖放仍直接开炮）。 */
			world->cursor_row = r;
			world->cursor_col = c;
			battle_actions_cannon_tap_px(&actions,
			                             (float)frame->rel_x, (float)frame->rel_y);
			}
		}

		return BATTLE_INPUT_TICK;
	}

    /* A level award is picked up first; only then does the six-second
     * original-style level fade and mower scoring sequence begin. */
    world->end_timer += dt;
    if(world->state==ST_WIN) {
        VictorySequence *v=&world->victory;
        if(!v->collected) {
            int accept=(frame->pressed & services->buttons->cross)!=0;
            if(frame->tap && frame->tap_x>=v->spawn_x-VICTORY_REWARD_W*0.5f &&
               frame->tap_x<=v->spawn_x+VICTORY_REWARD_W*0.5f &&
               frame->tap_y>=v->spawn_y-VICTORY_REWARD_H*0.5f &&
               frame->tap_y<=v->spawn_y+VICTORY_REWARD_H*0.5f) accept=1;
            if(accept) {
                battle_ui_button_click();   /* v229：结算页「确认 / 返回」是 UI 按钮 */
                /* v234：钱袋点开喷 5 枚金币，补一声金币音 —— 原来只有按钮音，
                 * 完全听不出"钱到手了"。其它奖励（卡 / 纸条 / 车钥匙）本来
                 * 就不带现金，沿用按钮音。
                 * 底部钱袋 UI 的显示不用在这里操心：battle_coin_flying()
                 * 已经把"钱袋未入账"这段算成金币在飞。 */
                if(v->kind==VICTORY_BAG) audio_sfx_play("CoinPick");
                /* v228：这一手只启动奖励动画。钱袋的 50 元改由 battle.c 的
                 * victory_bag_credit() 在金币飞回袋口后入账，故 value 恒为 0；
                 * 其它奖励（道具 / 纸条）本来就不带现金，路径不变。 */
                int value=victory_collect(v,world->end_timer);
                world->coin_balance+=value;world->coin_credit+=value;
                /* v142：场上阳光 / 钱币的「一次性全收」已经挪到胜利判定那一帧
                 * （battle.c 的 victory_start 之后），这里不再重复收集 ——
                 * 点奖励只负责拾取奖励本体、启动推车变金币的结算序列。 */
            }
        } else if(world->end_timer-v->collect_time>=VICTORY_DURATION) return BATTLE_WIN;
        return BATTLE_RUNNING;
    }
    if (world->state == ST_LOSE && world->end_timer >= LOSE_PRESENT_SEC &&
        (frame->pressed || frame->tap)) {
        battle_ui_button_click();
        return BATTLE_INPUT_RESTART;
    }
    return BATTLE_RUNNING;
}
