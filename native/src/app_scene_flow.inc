/* Pre-transition request routing: normalize the destination BEFORE
 * reading the old scene or running any leave/enter hooks.
 * Survival-card backtracking, mode tabs and temporary map cleanup are
 * intentionally ordered exactly as in the original app_goto() body. */
static int app_route_scene_request(int scene) {
    if (scene==SCENE_GALLERY && !debug_access_allowed()) scene=SCENE_MENU;
    /* Route every level-picker exit before SELECT clears the mode override. */
    if(scene==SCENE_SELECT && !app_level_is_survival() && !s_survival_resume) {
        int tab=app_level_is_challenge()?3:
                (app_level_is_vase() || app_level_is_izm())?1:
                app_level_is_minigame()?0:-1;
        if(tab>=0) { modes_request_tab(tab); scene=SCENE_MODES; }
    }
    /* v189：生存关卡在选卡界面按「返回」= 放弃本局，回生存页签（首次
     * 选卡与续战选卡都算）。不能落到 SCENE_SELECT —— 那个分支会清
     * s_level_override，把本局关卡丢掉、还会掉进冒险选关页。 */
    if (scene == SCENE_SELECT && (s_survival_resume || app_level_is_survival())) {
        s_survival_resume = 0;
        battle_survival_reset();
        s_level_override = NULL;
        modes_request_tab(2);
        scene = SCENE_MODES;
    }
    /* v132：MapChange 是战斗内的运行时覆盖，离开战斗后必须清掉，
     * 否则选关 / 入场预览会沿用上一局中途切换的地图背景与规则。
     * 进入 SCENE_BATTLE 时不清（本局的覆盖由 battle_start 复位）。
     * v189：续战选卡的两次跳转属于同一局战斗，覆盖必须一并保留。 */
    if (scene != SCENE_BATTLE && !s_survival_resume) battle_map_clear_runtime_map();
    return scene;
}

/* Scene-specific enter actions. Do not reorder PICK and BATTLE paths:
 * PICK may recursively call app_goto(BATTLE) for preset-deck modes.
 * In survival resume, PICK must not call battle_start or clear the world. */
static void app_scene_enter(int scene) {
	switch (scene) {
	case SCENE_MENU:   s_level_override = NULL; menu_enter(); break;
    case SCENE_PROFILES: profiles_enter(); break;
    case SCENE_AWARD: award_enter(); break;
    case SCENE_ALMANAC: almanac_enter(); break;
    case SCENE_ACHIEVEMENTS: achievements_enter(); break;
    case SCENE_OPTIONS: options_enter(); break;
    case SCENE_HELP: help_enter(); break;
	case SCENE_SELECT: s_level_override = NULL; select_enter(); break;
	case SCENE_PICK:
        if (s_survival_resume) {
            /* v189 生存续战：只重开选卡界面，绝不 battle_start()。
             * Game 世界（植物 / 阳光 / 割草机 / 墓碑 / 子弹 / 镜头）
             * 原封不动留在内存里，玩家确认后由 SCENE_BATTLE 分支用
             * battle_set_seeds() 换上新卡组，阵形接着上一轮继续打。 */
            pick_enter_resume();
            break;
        }
        render_prewarm_background(battle_map_background_sprite(app_level()));
        battle_start(app_level(), NULL, 0);
        battle_set_coin_balance(app.coins);
        battle_set_shop_features(app.shop_features);
        /* v165：砸罐子关没有选卡（原作 PacketBank.Value 为空）。开局卡组必须
         * 清空 —— battle_start 传 (NULL,0) 会走「全植物」兜底，不显式清一下，
         * 玩家一开局就拿到全部 416 张卡。清完直接进战斗。 */
        if (app_level_is_vase()) {
            battle_clear_seeds();
            app_goto(SCENE_BATTLE);
            break;
        }
        /* v193 我是僵尸：SeedBank.Method=Preset，卡组已在 battle_start 里由
         * izm_init_level() 按关卡数据装好（僵尸卡）。没有选卡环节，也不能
         * battle_clear_seeds()（那会把预设卡全清掉）。 */
        if (app_level_is_izm()) {
            app_goto(SCENE_BATTLE);
            break;
        }
		pick_enter();
		/* 原作：unlockPacket.Count <= seedbankPacketMax 时直接跳过选卡 */
		if (TD_PLANT_COUNT <= APP_MAX_SEEDS && app.picked_count == TD_PLANT_COUNT)
			app_goto(SCENE_BATTLE);
		break;
	case SCENE_BATTLE:
        render_prewarm_background(battle_map_background_sprite(app_level()));
        if (s_skip_seed_setup) {
            /* v194 断点续玩直达战场：快照已含卡组 / 卡片 CD / 耙子状态。
             * 整段跳过，否则空 app.picked 会把卡组洗掉、耙子再扣一次。 */
            s_skip_seed_setup = 0;
            s_rake_pending = -1;   /* v278：续战不摆草耙，清掉上一局的待踩账 */
            break;
        }
        /* v165：砸罐子关的卡只从罐子里出，不能用 app.picked 覆盖开局卡组。
         * v193：我是僵尸关的卡是 izm_init_level() 装的预设僵尸卡，同样不能被
         * 玩家选卡结果覆盖 —— 覆盖后 seed_count 会变成 app.picked_count(=0)，
         * 整局一张僵尸卡都放不出来。 */
        if (!app_level_is_vase() && !app_level_is_izm()) {
            /* v384：普通卡槽 + 原版卡槽合并成一副卡组，战斗里两边 UI 完全一样。 */
            int all[APP_MAX_SEEDS];
            int n = app_pick_all(all);
            battle_set_seeds(all, n);
        }
        if (s_survival_resume) {
            /* v189：新卡组已装好，解除波次层的「等选卡」暂停，下一帧开门。
             * 这里不消耗耙子 —— 它是开局消耗品，一轮续战不该再扣一次。 */
            s_survival_resume = 0;
            battle_survival_resume();
        } else {
            /* Original prefers a sun rake, lands on a land lane only, and
             * spends one only when a zombie actually trips it (v278).
             * v193：IZM 没有推车 / 耙子生效的场景，不摆也不扣。 */
            if (!app_level_is_izm()) app_apply_rake();
        }
		break;
	case SCENE_GALLERY: gallery_enter(); break;
    case SCENE_SHOP: shop_enter(); break;
	case SCENE_ZEN:  zen_enter(); break;
    case SCENE_BEGHOULED: render_beghouled_enter(); beghouled_enter(); break;
    case SCENE_MODES: modes_enter(); break;
	default: break;
	}
}

static int scene_uses_battle_assets(int scene) {
    return scene == SCENE_PICK || scene == SCENE_BATTLE || scene == SCENE_AWARD;
}

static void app_release_battle_art(void) {
    battle_render_reset_history();
    battle_render_background_release();
    render_release_background_cache();
    battle_render_assets_release();
    dave_sprite_release();
    battle_pause_menu_release_art();
    battle_tutorial_release_art();
    (void)png_sprite_cache_purge_idle();
}

/* Implemented by main.c; never allocates textures or touches gameplay. */
extern void pvz_log_scene_memory_event(const char *phase,int scene);

void app_goto(int scene) {
    scene = app_route_scene_request(scene);
	int prev_scene = app.scene;
    const int from_picker_shop = prev_scene == SCENE_SHOP && s_shop_return_scene == SCENE_PICK;
    const int entering_picker_shop = prev_scene == SCENE_PICK && scene == SCENE_SHOP;
    if(prev_scene!=scene)pvz_log_scene_memory_event("before_leave",prev_scene);
    /* A forced scene exit cannot carry a failed prior battle commit forward. */
    if (prev_scene == SCENE_BATTLE && scene != SCENE_BATTLE)
        app_checkpoint_reset_pending();
    /* v276：只有「真正从别的界面进商店」才记来源；商店内部再刷一次
     * app_goto(SCENE_SHOP) 不能把来源覆盖成商店自己，否则返回键会原地打转。 */
    if(scene==SCENE_SHOP && prev_scene!=SCENE_SHOP) s_shop_return_scene=prev_scene;
    if((prev_scene==SCENE_OPTIONS||prev_scene==SCENE_HELP)&&scene!=prev_scene)settings_scene_leave();
    if(prev_scene!=scene){png_sprite_cache_clear_requests();render_clear_deferred();plant_sprite_reset_instances();zombie_sprite_reset_history();}
    if(prev_scene==SCENE_BEGHOULED && scene!=SCENE_BEGHOULED)render_beghouled_leave();
    if (prev_scene == SCENE_SHOP && scene != SCENE_SHOP) shop_clear_grey_art();
    /* The menu and shop stay warm through level selection and seed picking. */
    if (prev_scene != scene &&
        (scene == SCENE_BATTLE || scene == SCENE_BEGHOULED || scene == SCENE_COUNT)) {
        menu_leave();
        shop_leave();
        texture_retire_flush();
    }
    if(prev_scene==SCENE_PICK && scene!=SCENE_PICK)pick_leave();
    if(prev_scene==SCENE_AWARD && scene!=SCENE_AWARD)award_leave();
    if(prev_scene==SCENE_PROFILES && scene!=SCENE_PROFILES)profiles_leave();
    if(prev_scene==SCENE_ZEN && scene!=SCENE_ZEN)zen_release_art();
    if(prev_scene==SCENE_ACHIEVEMENTS && scene!=prev_scene)achievements_leave();
    if (prev_scene == SCENE_ALMANAC && scene != prev_scene) almanac_leave();
    if (prev_scene != scene && scene != SCENE_MENU && scene != SCENE_ALMANAC)
        almanac_release_shell();
    if((prev_scene==SCENE_MODES||prev_scene==SCENE_SELECT) && scene!=SCENE_MODES && scene!=SCENE_SELECT)mode_ui_unload();
    /* The achievements view draws only its own 16 resident PNGs, never an
     * animated plant/zombie sprite. Reclaim the animation cache here so its
     * GPU pages and CPU decoded copies do not crowd the artwork loaded by
     * achievements_enter(). Configured budget/policy are preserved, and the
     * next gameplay scene repopulates the cache on demand. */
    if (prev_scene != scene && (scene == SCENE_PROFILES ||
        ((scene_uses_battle_assets(prev_scene) || from_picker_shop) &&
         !scene_uses_battle_assets(scene) && !entering_picker_shop))) {
        app_release_battle_art();
    } else if (prev_scene != scene && scene == SCENE_ACHIEVEMENTS) {
        (void)png_sprite_cache_purge_idle();
    } else if (prev_scene != scene && scene == SCENE_PICK && !from_picker_shop &&
               !s_survival_resume && !s_level_override) {
        int types[TD_ZOMBIE_DEF_COUNT], weights[TD_ZOMBIE_DEF_COUNT];
        int count = battle_entry_roster(app_level(), types, weights, TD_ZOMBIE_DEF_COUNT);
        zombie_sprite_prune_level_pages(types, count);
        texture_retire_flush();
    }
    if(prev_scene!=scene)pvz_log_scene_memory_event("after_leave",prev_scene);
	pvz_log_scene_transition(scene, 0);
	app.scene = scene;
	/* v276：软返回（商店「返回」回选卡界面）只切场景，不跑任何 enter()。
	 * 标志先取走再清零，switch 里若有递归 app_goto() 也不会误继承。 */
	int skip_enter=s_goto_skip_enter;
	s_goto_skip_enter=0;
	if(!skip_enter) {
    app_scene_enter(scene);
    } else if(scene==SCENE_PICK) {
        /* app_shop_back() retains the deck and picker camera state.
         * Only GPU-only picker artwork is reconstructed before first draw. */
        pick_resources_ensure();
    }
	audio_sfx_stop_all();   /* 切场景不把上一场景的音效带过去 */
	/* v97 商店开合声（原作 Shop / ShopClose）。必须放在 stop_all 之后，
	 * 否则刚播就被自己掐掉。 */
	if (scene == SCENE_SHOP) audio_sfx_play("ShopOpen");
	else if (prev_scene == SCENE_SHOP) audio_sfx_play("ShopClose");
	app_scene_music(app.scene);
	pvz_log_scene_transition(scene, 1);
}

/* v276：戴夫商店「返回」—— 通配回到进入商店前的那个界面，而不是固定回主菜单。
 *   主菜单 -> 商店 -> 返回 = 主菜单
 *   选卡   -> 商店 -> 返回 = 选卡（已勾的卡、页、焦点、入场阶段全保留）
 *   禅境   -> 商店 -> 返回 = 禅境
 * 以后无论从哪个界面加商店入口，都由 app_goto() 自动记账，这里不用再列 case。
 * SCENE_PICK 必须走软返回：常规 app_goto(SCENE_PICK) 会重跑 battle_start() +
 * pick_enter()，把 app.picked 清空、入场动画重播，玩家进商店买张卡回来
 * 卡组就没了。其它场景照常跑各自的 enter()。 */
