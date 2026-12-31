static int app_battle_consume_credits(void) {
    int progress_changed=0;
        /* v278：草耙被踩到才扣库存。battle_take_rake_credit 取走即清零，
         * 所以一局只扣一根；没踩就退出再进，库存原样。 */
        if (s_rake_pending >= 0 && battle_take_rake_credit()) {
            if (app.rake_stock[s_rake_pending] > 0) --app.rake_stock[s_rake_pending];
            s_rake_pending = -1;
            progress_changed=1;
        }
        int64_t earned=battle_take_coin_credit();
        if(earned>0) {
            if(app.coins>INT64_MAX-earned)app.coins=INT64_MAX;
            else app.coins+=earned;
            progress_changed=1;
        }
        /* v201：战场上捡到的巧克力同样"取走才落盘"，与金币一个节奏。
         * 只加计数、不弹提示 —— 掉落本身已经有音效，多一个弹窗反而吵。 */
        int choco = battle_take_chocolate_credit();
        if (choco > 0) {
            if (app.chocolate > 999999 - choco) app.chocolate = 999999;
            else app.chocolate += choco;
            progress_changed=1;
        }
        /* v201：战场上捡到的禅境盆栽直接种进温室（原版掉到手的盆栽就是进
         * Zen Garden）。园子满了折成钻石价 —— 与 battle_world_grant_coin 的
         * 折算口径一致，玩家不会因为园满而白丢一次掉落。 */
        for (int zs = battle_take_zen_pot_credit(); zs > 0;
             zs = battle_take_zen_pot_credit()) {
            if (zen_place(zs - 1, ZEN_GARDEN_MAIN) >= 0) {
                zen_save();
            } else {
                app.coins += 100;      /* COIN_VALUE_DIAMOND */
                progress_changed=1;
            }
        }
    return progress_changed;
}
static int app_battle_record_first_clears(void) {
    int progress_changed=0;
		/* v166 生存无尽档：首轮 20 波清空记一次通关徽章（关卡不结束、继续循环）。 */
		if (app_level_is_survival() && battle_survival_first_clear()) {
            achievements_unlock(ACH_IMMORTAL);
			if (app_mark_level_completed(app_level()->name)) progress_changed=1;
		}
		/* v274 我是僵尸·无尽：同上，清掉第一轮就记一次通关（之后继续换阵打，
		 * 与原版 I,Zombie Endless 一样没有终局）。 */
		if (app_level_is_izm() && battle_izm_take_first_clear()) {
			if (app_mark_level_completed(app_level()->name)) progress_changed=1;
		}
		/* v287 破罐者·无尽：同上，清掉第一轮就记一次通关（之后继续换阵打，
		 * 与原版 ScaryPotter Endless 一样没有终局）。 */
		if (app_level_is_vase() && battle_vase_take_first_clear()) {
			if (app_mark_level_completed(app_level()->name)) progress_changed=1;
		}
    return progress_changed;
}
/* Extracted event outcome; preserve its original side-effect and save order. */
static void app_battle_on_restart(void) {
			/* 玩家按 R 主动重开：旧局作废，从第 0 波重新攒存档点。 */
			if (app_level_is_survival()) {
				int idx = battle_checkpoint_index();
				if (!battle_checkpoint_clear()) {
                    app_checkpoint_defer(BATTLE_RESTARTED);
                    return;
                }
				battle_checkpoint_begin(idx);
			}
            /* v193：IZM 重开不消耗耙子（该模式没有推车 / 耙子语义）。 */
            if (!app_level_is_izm()) app_apply_rake();
		}

/* Extracted event outcome; preserve its original side-effect and save order. */
static void app_battle_completion_rollback(int count, int64_t coins, int frontier) {
    if (app.completed_count > count)
        memset(app.completed_levels[count], 0, sizeof(app.completed_levels[count]));
    app.completed_count = count;
    app.coins = coins;
    app.max_unlocked = frontier;
}
static int app_battle_win_survival(void) {
    int count=app.completed_count;
    int64_t coins=app.coins;
    int frontier=app.max_unlocked;
    /* Non-endless survival: save the completion marker before deleting the
     * checkpoint. On failure leave both the mode state and checkpoint alone. */
    if (app_mark_level_completed(app_level()->name) && !app_save_progress()) {
        app_battle_completion_rollback(count,coins,frontier);
        return 0;
    }
    if (!battle_checkpoint_clear()) return 0;
    app.award_plant[0] = '\0';
    app.award_plant_count = 0;
    modes_request_tab(2);
    battle_survival_reset();
    s_level_override = NULL;
    battle_checkpoint_begin(-1);
    app_goto(SCENE_MODES);
    return 1;
}
static int app_battle_win_minigame(void) {
    int count=app.completed_count;
    int64_t coins=app.coins;
    int frontier=app.max_unlocked;
    if (app_level_is_challenge()) {
        /* Only the first clear grants challenge currency. Completion and
         * payout must be committed in one ProgressRecord before showing
         * the award screen; future retries restore the original state. */
        int first=!app_level_completed(app_level()->name);
        app_award_fill(app_level()->name);
        if (first) {
            if (app_mark_level_completed(app_level()->name))
                app_challenge_grant_coins(app_level()->name);
            if (!app_save_progress()) {
                app_battle_completion_rollback(count,coins,frontier);
                return 0;
            }
        }
        modes_request_tab(3);
        app_goto(first ? SCENE_AWARD : SCENE_MODES);
        return 1;
    }
    if (app_level_is_vase() || app_level_is_izm()) {
        if (app_mark_level_completed(app_level()->name) && !app_save_progress()) {
            app_battle_completion_rollback(count,coins,frontier);
            return 0;
        }
        app.award_plant[0] = '\0';
        app.award_plant_count = 0;
        modes_request_tab(1);
        app_goto(SCENE_MODES);
        return 1;
    }
    if (app_mark_level_completed(app_level()->name) && !app_save_progress()) {
        app_battle_completion_rollback(count,coins,frontier);
        return 0;
    }
    app.award_plant[0] = '\0';
    app.award_plant_count = 0;
    app_goto(SCENE_MODES);
    return 1;
}
static int app_battle_win_adventure(void) {
    int count=app.completed_count;
    int64_t coins=app.coins;
    int old_frontier=app.max_unlocked;
    int old_clears=app.adventure_clear_count;
    const char *reward=app_level_reward_plant(app_level()->name);
    app_award_fill(app_level()->name);
    app_mark_level_completed(app_level()->name);
    /* v391：白屏排查打点 —— 结算各阶段。每条都强制 flush，
     * 白屏（链路挂死）时 boot.log 的最后一条 WIN_FLOW 钉死卡点。 */
    { extern void pvz_log_flow(const char *fmt,...);
      pvz_log_flow("win_adventure level=%s reward=%s idx=%d",
                   app_level()->name,reward?reward:"(none)",app.level_index); }
    /* Never regress the unlock frontier when earlier stages are replayed. */
    int i=app.level_index;
    int next=i+1;
    if (i == app_level_count() - 1 && !strcmp(app_level()->name, app_level_at(i)->name) &&
        app.adventure_clear_count < 2147483647)
        ++app.adventure_clear_count;
    if(i>app.max_unlocked && i<app_level_count())app.max_unlocked=i;
    if(next>app.max_unlocked && next<app_level_count())app.max_unlocked=next;
    if(!app_save_progress()) {
        /* v391：存档失败 -> 回滚 + checkpoint 重试（白屏嫌疑点之一）。 */
        { extern void pvz_log_flow(const char *fmt,...);
          pvz_log_flow("win_adventure save FAILED -> rollback+defer"); }
        app_battle_completion_rollback(count,coins,old_frontier);
        app.adventure_clear_count=old_clears;
        return 0;
    }
    /* v391：存档成功，即将切奖励页 / 下一关（app_goto 里已有
     * "scene N entering/entered" 双打点，夹住 app_scene_enter 的全程）。 */
    { extern void pvz_log_flow(const char *fmt,...);
      pvz_log_flow("win_adventure save ok -> goto %s",
                   (reward && reward[0])?"SCENE_AWARD":"next_level"); }
    if(reward && reward[0])app_goto(SCENE_AWARD);
    else app_goto_next_level();
    return 1;
}
static int app_battle_win(void) {
    /* v391：白屏排查打点 —— 胜利事件入口（覆盖生存 / 小游戏 / 冒险三分支）。 */
    { extern void pvz_log_flow(const char *fmt,...);
      pvz_log_flow("app_battle_win level=%s survival=%d minigame=%d challenge=%d",
                   app_level()->name,app_level_is_survival(),app_level_is_minigame(),
                   app_level_is_challenge()); }
    int old_result = app.last_result;
    app.last_result = 1;
    int ok = app_level_is_survival() ? app_battle_win_survival() :
             app_level_is_minigame() ? app_battle_win_minigame() :
             app_battle_win_adventure();
    /* v391：分支结算完成；ok=0 = 回滚后转 checkpoint 重试。 */
    { extern void pvz_log_flow(const char *fmt,...);
      pvz_log_flow("app_battle_win ok=%d",ok); }
    if (!ok) app.last_result = old_result;
    return ok;
}
/* Never re-enter battle_update() after a one-shot victory event.
 * All reward and unlock mutations are rolled back on failed progress writes. */
static void app_battle_on_win(void) {
    if (!app_battle_win()) app_checkpoint_defer(BATTLE_WIN);
}

static void app_battle_on_pick_cards(void) {
            /* v274：暂停菜单「重新开始」= 放弃本局，回选卡界面而不是
             * 就地重置战斗。app_goto(SCENE_PICK) 内部会 battle_start()
             * 重置战斗世界 + pick_enter() 清空已选卡；耙子在随后进入
             * SCENE_BATTLE 时由既有分支统一消耗，这里不要重复扣。 */
            if(app_level_is_survival()) {
                int idx=battle_checkpoint_index();
                if (!battle_checkpoint_clear()) {
                    app_checkpoint_defer(BATTLE_PICK_CARDS);
                    return;
                }
                battle_checkpoint_begin(idx);
            }
            if (!app_save_progress()) {
                app_checkpoint_defer(BATTLE_PICK_CARDS);
                return;
            }
            app_goto(SCENE_PICK);
        }

/* Extracted event outcome; preserve its original side-effect and save order. */
static void app_battle_on_back(int ev) {
            int was_survival=app_level_is_survival();
            if(was_survival) {
                if (!battle_checkpoint_save(1)) {
                    app_checkpoint_defer(ev);
                    return;
                }
                /* Commit persistent progress before leaving the battle. */
                if (!app_save_progress()) {
                    app_checkpoint_defer(ev);
                    return;
                }
                battle_checkpoint_begin(-1);
                battle_survival_reset();s_survival_resume=0;
            } else {
                (void)app_save_progress();
            }
            if(ev==BATTLE_SELECT_LEVEL && was_survival){modes_request_tab(2);app_goto(SCENE_MODES);}
            else app_goto(ev==BATTLE_MAIN_MENU ? SCENE_MENU : SCENE_SELECT);
		}

/* Extracted event outcome; preserve its original side-effect and save order. */
static void app_battle_on_loss(int ev) {
			/* 生存关退出/失败回生存页签（同 WIN 分支，需显式指定 tab 2）。
			 * v189：一并清掉生存状态；中途在续战选卡按返回时，上面的
			 * app_goto 重定向已经做过这件事。 */
			if (app_level_is_survival()) {
				/* v194：主动退出写「精确快照」（半波僵尸 / 子弹 / 计时
				 * 也一并留下，下次进来接着打）；失败则本局作废，避免
				 * 靠读档无限重试同一波。必须在 reset 之前写 —— save
				 * 要确认当前仍是生存关、波次模块还认得 g_surv_cfg。 */
				int ok = (ev == BATTLE_QUIT)
                    ? battle_checkpoint_save(1) : battle_checkpoint_clear();
                if (!ok) {
                    app_checkpoint_defer(ev);
                    return;
                }
                app.last_result = (ev == BATTLE_LOSE) ? -1 : 0;
				battle_checkpoint_begin(-1);
				modes_request_tab(2);
				battle_survival_reset();
				s_level_override = NULL;
				s_survival_resume = 0;
				app_goto(SCENE_MODES);
				return;
			}
			app.last_result = (ev == BATTLE_LOSE) ? -1 : 0;
			/* 小游戏退出/失败回小游戏菜单，不要掉进冒险选关。 */
			if (app_level_is_minigame()) {
				if (app_level_is_challenge()) modes_request_tab(3);
				/* v193：解谜页失败或主动退出同样回解谜页签，不要落到 tab 0。 */
				else if (app_level_is_vase() || app_level_is_izm()) modes_request_tab(1);
				app_goto(SCENE_MODES);
			} else app_goto(SCENE_SELECT);
		}
static void app_battle_finish_event(int ev) {
		/* v189 生存模式：一轮攻势清场 -> 回 Choose Your Seeds。
		 * 注意不能在这里调 battle_start()：它会清空 Game 世界，阵形就没了。
		 * app_goto(SCENE_PICK) 走续战分支，只重开选卡界面。 */
		if (ev == BATTLE_RUNNING && app_level_is_survival() &&
		    battle_survival_round_end()) {
			/* v194：一轮攻势打完、正要回选卡 —— 天然存档点，把完整阵形
			 * 与波次一起落盘；中途强退也能从这里续。 */
			if (!battle_checkpoint_save(0)) {
                app_checkpoint_defer(BATTLE_RUNNING);
                return;
            }
			battle_checkpoint_mark_saved();
			s_survival_resume = 1;
			app_goto(SCENE_PICK);
			return;
		}
		if (ev == BATTLE_RESTARTED) {
            app_battle_on_restart();
        } else if (ev == BATTLE_WIN) {
            app_battle_on_win();
        } else if(ev==BATTLE_PICK_CARDS) {
            app_battle_on_pick_cards();
        } else if(ev==BATTLE_SELECT_LEVEL || ev==BATTLE_MAIN_MENU) {
            app_battle_on_back(ev);
        } else if (ev == BATTLE_LOSE || ev == BATTLE_QUIT) {
            app_battle_on_loss(ev);
        }
}

static void app_update_battle(float dt) {
    if (s_checkpoint_retry_active) {
        /* Freeze battle_update(), pickups and first-clear grants until the
         * pending durable operation succeeds. Retry only once per 2s. */
        s_checkpoint_retry_t += dt;
        if (s_checkpoint_retry_t >= 2.0f) {
            int ev = s_checkpoint_retry_event;
            s_checkpoint_retry_active = 0;
            s_checkpoint_retry_t = 0.0f;
            if (ev == BATTLE_RUNNING) {
                /* Round-end is ONE-SHOT; invoking battle_survival_round_end()
                 * again loses the event. Retry only the durable snapshot,
                 * leaving the same Game world frozen until save succeeds. */
                if (battle_checkpoint_save(0)) {
                    battle_checkpoint_mark_saved();
                    s_survival_resume = 1;
                    app_goto(SCENE_PICK);
                } else {
                    app_checkpoint_defer(ev);
                }
            } else {
                app_battle_finish_event(ev);
            }
        }
        return;
    }
		/* v202：礼盒掉落的前提每帧同步 —— 战斗中途温室被种满就立刻停掉，
		 * 卖掉一株腾出空位又自动恢复（原作 CanDropPottedPlantLoot 也是现查）。
		 * 必须放在 battle_update 之前：僵尸死亡掷掉落表发生在它内部。 */
		battle_set_zen_loot_enabled(app_zen_loot_ok());
		int ev = battle_update(dt);
		/* v194：每一波清空就是一个自动存档点。放在 battle_update 之后，
		 * 保证这一帧 zombie_alive_count / wave_idx 已经结算完毕。 */
		if (app_level_is_survival() && ev == BATTLE_RUNNING)
			battle_checkpoint_tick();
    /* Apply all credits and endless clear marks first; one progress record
     * covers the accumulated mutations for this battle update. */
    int progress_changed = app_battle_consume_credits();
    progress_changed |= app_battle_record_first_clears();
    if (progress_changed) (void)app_save_progress();
    app_battle_finish_event(ev);
}

