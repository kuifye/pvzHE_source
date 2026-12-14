#include "asset_path.h"
#include "texture_retire.h"
/* v224：第一章 1-5 的戴夫铲子教程。流程与文案来源见 battle_tutorial.h 顶部注释。
 *
 * 这里只做三件事：记住当前是教程的哪一步、数草坪上还剩几株豌豆向日葵、
 * 把提示画在 HUD 之上。世界推进/暂停由输入层（battle_input.c 的对话拦截）
 * 和动作层（battle_actions_dig 的挖除回调）驱动，本文件不含任何玩法改动。
 */
#include <math.h>
#include <string.h>
#include <vita2d.h>

#include "battle_internal.h"
#include "battle_tutorial.h"
#include "profile.h"
#include "battle_world.h"
#include "battle_render.h"   /* SHOVEL_BTN_X / Y / W / H：PICKUP 闪烁框对着铲子按钮 */
#include "render.h"          /* draw_text / draw_text_right / text_width */
#include "audio_sfx.h"       /* 2406 那句带 {SCREAM}：播 CrazyDaveScream1 */
#include "plant_behavior.h"  /* pb_type_of_name */
#include "png_sprite_cache.h"   /* v243：戴夫对话动画按条取帧 */
#include "plant_sprite.h"
#include "dave_clips.h"
#include "animation_data_path.h"
#include "dave_sprite.h"         /* v243：Idle/SmallTalk/MediumTalk/Blahblah/Crazy */

/* 杂交版 2.6.1 LawnStrings.txt 原文（GBK -> UTF-8 照抄）。
 * 2404 在原文件里被排版断成两行（"…清理下你的草 / 坪。"），这里合回一句。 */
static const char *const TUT_INTRO_LINES[] = {
	"听好，我有个惊喜要给你。",        /* CRAZY_DAVE_2403 */
	"但是首先，你必须清理下你的草坪。", /* CRAZY_DAVE_2404 */
	"用你的铲子挖出那些植物！",        /* CRAZY_DAVE_2405 */
	"开始挖吧！"                       /* CRAZY_DAVE_2406（{MOUTH_SMALL_OH}{SCREAM} 去掉） */
};
#define TUT_INTRO_LINES_COUNT ((int)(sizeof(TUT_INTRO_LINES) / sizeof(TUT_INTRO_LINES[0])))

/* v246: per-line voice. Original Asset/Config/Npc/Talk/Level1_5/Level1_5Talk.json
 * carries an Audio field per line: AudioStreamRandomizer names CrazyDaveShort /
 * CrazyDaveLong / CrazyDaveExtralong / CrazyDaveCrazy, real files <base>1..3.
 * One fixed variant per line (no per-line random, so a line never changes
 * length between runs). Line 4 keeps CrazyDaveScream1 -- CRAZY_DAVE_2406 has
 * {SCREAM}. All four are in the resident sfx pack (gen_sfx_pcm.py RESIDENT). */
static const char *const TUT_INTRO_VOICE[] = {
	"CrazyDaveShort1",
	"CrazyDaveShort2",
	"CrazyDaveShort3",
	"CrazyDaveScream1"
};

/* v247：挖完之后不是一句就收工。原作这两句连着：
 *   2410 好的，干得不错，现在给你个惊喜……
 *   2412 {SHOW_WALLNUT} 嘿，拿好这个坚果！
 * 第二句的 {SHOW_WALLNUT} 就是戴夫把坚果举给你看的那一下（见 tut_nut_draw），
 * 说完再点一下才真正开打。 */
static const char *const TUT_DONE_LINES[] = {
	"好的，干得不错，现在给你个惊喜……",   /* CRAZY_DAVE_2410 */
	"嘿，拿好这个坚果！"                    /* CRAZY_DAVE_2412 */
};
#define TUT_DONE_LINES_COUNT ((int)(sizeof(TUT_DONE_LINES) / sizeof(TUT_DONE_LINES[0])))

static const char *const TUT_DONE_VOICE_LINES[] = {
	"CrazyDaveExtralong1",   /* 2410 长句 */
	"CrazyDaveShort1"        /* 2412 短促一句 */
};

#define TUT_ADVICE_PICKUP "点击或按 X 选中铲子"                       /* ADVICE_CLICK_SHOVEL */
#define TUT_ADVICE_DIG    "点击移除一颗植物！"                    /* ADVICE_CLICK_PLANT */
#define TUT_ADVICE_KEEP   "一直挖吧，直到你的草坪上没有植物！"     /* ADVICE_KEEP_DIGGING */

#define TUT_LEVEL_NAME "Level1_5"
#define TUT_TARGET_PLANT "PlantSunflowerPea"

/* ---- 版面（960x540）----
 * v244：戴夫放大成半身特写占左下（见下方 DAVE_DRAW_*），台词走他头上的
 * 原作风气泡；操作提示仍是底部居中一条窄条（原作 MessageStyle.HINT_STAY）。 */
#define TUT_ADVICE_Y 504.0f
#define TUT_ADVICE_PX 2.0f

static int s_state = BTUT_OFF;
/* Independent of the blocking Dave/shovel sequence: this guide never pauses combat. */
enum { GUIDE_OFF, GUIDE_PLANT, GUIDE_DROP_PENDING, GUIDE_SUN };
static int s_guide;
static void guide_drop(Game *w){
	if(s_guide==GUIDE_DROP_PENDING && w && w->state==ST_PLAY && battle_world_drop_guide_sun(w))
		s_guide=GUIDE_SUN;
}
void battle_guide_planted(Game *w){
	if(s_guide!=GUIDE_PLANT || !w || w->state!=ST_PLAY)return;
	s_guide=GUIDE_DROP_PENDING;
	guide_drop(w);
}
void battle_guide_picked_sun(void){if(s_guide==GUIDE_SUN)s_guide=GUIDE_OFF;}
int battle_guide_waiting_first_plant(void){return s_guide==GUIDE_PLANT || s_guide==GUIDE_DROP_PENDING;}
static int s_line;          /* 对话当前句下标 */
static int s_target_type;   /* PlantSunflowerPea 的 TD_PLANTS 下标（1-based），0 = 没解析到 */

/* v243：气泡弹出 + 戴夫动画的起始计时（按 state*100+line 变化重置） */
static int   s_draw_key = -1;
static float s_line_start;
static float s_ui_time;

static int tut_targets_left(const Game *w) {
	if (!w || s_target_type <= 0) return 0;
	int n = 0;
	for (int r = 0; r < MAX_ROWS; ++r)
		for (int c = 0; c < GRID_MAX_COLS; ++c)
			for (int s = 0; s < TD_SLOT_COUNT; ++s) {
				const Plant *p = &w->plants[r][c][s];
				if (p->used && p->type == s_target_type) ++n;
			}
	return n;
}

void battle_tutorial_begin(const char *level_name, int level_completed, int shovel_owned) {
	s_guide=level_name && !strcmp(level_name,"Level1_1") && !level_completed &&
	        profile_guide_enabled() ? GUIDE_PLANT : GUIDE_OFF;
	s_state = BTUT_OFF;
	s_line = 0;
	s_target_type = 0;
	s_draw_key = -1;
	s_line_start = 0.0f;
    s_ui_time=0.0f;
	if (!level_name || strcmp(level_name, TUT_LEVEL_NAME) != 0) return;
	/* 已通关说明这关打过一遍了，教程是一次性的（原作靠关卡进度，不另存标记）。 */
	if (level_completed) return;
	/* v226：铲子要 1-4 通关才到手。进 1-5 必然是 1-4 已过，这里只兜作弊跳关 ——
	 * 没铲子就别播，免得「点铲子」那段永远做不完。 */
	if (!shovel_owned) return;
	s_target_type = pb_type_of_name(TUT_TARGET_PLANT);
	if (s_target_type <= 0) return;   /* 表里没有这株就不播，免得教程永远收不了尾 */
	/* v249：收尾要展示坚果，提前把它的 Idle 首页排进加载队列，
	 * 免得弹出那一帧取不到页（plant_sprite_draw 缺页时不画占位）。 */
	plant_sprite_prefetch("PlantWallnut", 0);
	dave_sprite_prepare();
	s_state = BTUT_DIALOG_INTRO;
	s_line = 0;
	audio_sfx_play(TUT_INTRO_VOICE[0]);
}

int battle_tutorial_state(void) { return s_state; }
int battle_tutorial_blocks_world(void){return s_state!=BTUT_OFF;}
void battle_tutorial_advance_clock(float dt){if(s_state!=BTUT_OFF && dt>0.0f)s_ui_time+=dt;}

int battle_tutorial_dialog_active(void) {
	return s_state == BTUT_DIALOG_INTRO || s_state == BTUT_DIALOG_DONE;
}

void battle_tutorial_tap(void) {
	if (s_state == BTUT_DIALOG_INTRO) {
		if (++s_line >= TUT_INTRO_LINES_COUNT) {
			s_state = BTUT_PICKUP;
			s_line = 0;
		} else {
			audio_sfx_play(TUT_INTRO_VOICE[s_line]);
		}
	} else if (s_state == BTUT_DIALOG_DONE) {
		/* 2412 是最后一句：读完再点一下才开打 */
		if (++s_line >= TUT_DONE_LINES_COUNT) {
			s_state = BTUT_OFF;
			s_line = 0;
		} else {
			audio_sfx_play(TUT_DONE_VOICE_LINES[s_line]);
		}
	}
}

void battle_tutorial_shovel_taken(void) {
	if (s_state == BTUT_PICKUP) s_state = BTUT_DIG;
}

/* 原作 Board.cpp:4755：DIG 状态放下铲子退回 PICKUP。挖成功那一手也会走
 * shovel_drop()，但那时 dig_done() 已经把状态推进到 KEEP / DONE，
 * 这里只认 DIG，所以不会把「挖完一株」又倒回「去拿铲子」。 */
void battle_tutorial_shovel_dropped(void) {
	if (s_state == BTUT_DIG) s_state = BTUT_PICKUP;
}

void battle_tutorial_dig_done(Game *w) {
	if (s_state != BTUT_DIG && s_state != BTUT_KEEP) return;
	if (tut_targets_left(w) == 0) {
		s_state = BTUT_DIALOG_DONE;   /* 原作 COMPLETED -> 戴夫 2410 */
		s_line = 0;
		audio_sfx_play(TUT_DONE_VOICE_LINES[0]);
	} else {
		s_state = BTUT_KEEP;
	}
}

void battle_tutorial_tick(Game *w) {
	if(s_guide==GUIDE_DROP_PENDING)guide_drop(w);
	if (s_state != BTUT_DIG && s_state != BTUT_KEEP) return;
	/* 三株也可能被僵尸啃掉 / 被别的植物效果清掉，不只铲除一条路。 */
	if (tut_targets_left(w) == 0) {
		s_state = BTUT_DIALOG_DONE;
		s_line = 0;
		audio_sfx_play(TUT_DONE_VOICE_LINES[0]);
	}
}

/* ---- 绘制 ---- */

/* 对话 = 动画戴夫 + 原作风气泡（对齐 NpcBase.Talk()：播说话 clip + 气泡 0->1）。
 * 五条 clip 来自 dave_clips.h（Idle/SmallTalk/MediumTalk/Blahblah/Crazy，
 * v244 起统一按 stage 窗 x[340,800] y[816,1700] 烘成 266x512、每条 <=12 帧）。
 * 每句配一条 talk clip，播完接 Idle 循环；气泡以尾巴尖为支点 easeOutBack 0->1。 */

/* v244 版面：戴夫放大到"塞满屏幕 2/3、下半身出屏"。
 * 源帧 266x512（stage 窗 x[340,800] y[816,1700]，只到腰），显示高 740（1.45x），
 * 顶边 -92 让窗顶出屏；人物头顶因此落在 y≈180，屏幕底 y=540 正好切在腰部，
 * 画面上只剩上半身。换算：头顶在帧内 187.7px -> -92 + 187.7*(740/512) ≈ 179。 */
#define DAVE_DRAW_X        8.0f
#define DAVE_DRAW_TOP      (-92.0f)
#define DAVE_DRAW_H        740.0f

/* 气泡用原作贴图（npc/dave/DaveTalkBubble.png，210x137，尾巴已翻到左侧）。
 * 高度按 1:1 绘制、不做纵向缩放，尾巴形状不失真；宽度靠九宫格中间那段拉伸。 */
#define BUBBLE_TEXT_PX     2.0f     /* +18% readable dialogue; applies to tutorial and gift dialogue */
#define BUBBLE_MAX_W       740.0f   /* includes easeOutBack overshoot within 960px screen */
#define BUBBLE_PAD_X       28.0f
#define BUBBLE_MIN_W       380.0f
#define BUBBLE_H           137.0f
#define BUBBLE_X           120.0f   /* 尾巴尖落在 174，正好对着戴夫脑袋中心 178 */
#define BUBBLE_Y           40.0f      /* 视觉底边 40+110=150，尾巴尖 177，抵着头顶 179 */
#define BUBBLE_POP_TIME    0.5f

static float tut_pop_scale(float t) {
	if (t <= 0.0f) return 0.0f;
	if (t >= 1.0f) return 1.0f;
	const float c1 = 1.70158f, c3 = c1 + 1.0f;
	float u = t - 1.0f;
	return 1.0f + c3*u*u*u + c1*u*u;   /* easeOutBack */
}

static void tut_draw_bubble(float bx, float by, float bw, float bh, float s,
                            const char *text) {
	if (s <= 0.001f) return;
	if (bw > BUBBLE_MAX_W) bw = BUBBLE_MAX_W;
	vita2d_texture *tex = png_sprite_texture(DAVE_BUBBLE_FILE, 1);
	if (!tex) return;

	float ky   = bh / DAVE_BUBBLE_SRC_H;
	float sl   = DAVE_BUBBLE_CAP_L  * ky;
	float st   = DAVE_BUBBLE_TAIL_W * ky;
	float sr   = DAVE_BUBBLE_CAP_R  * ky;
	float msrc = DAVE_BUBBLE_SRC_W - DAVE_BUBBLE_CAP_L - DAVE_BUBBLE_TAIL_W - DAVE_BUBBLE_CAP_R;
	float mid  = bw - sl - st - sr;
	if (mid < 1.0f) mid = 1.0f;

	/* 尾巴尖 = 弹出缩放的支点：气泡从戴夫脑袋那儿鼓出来 */
	float ax = bx + sl + st * 0.5f;
	float ay = by + bh;

	float dx[4] = { bx, bx + sl, bx + sl + st, bx + bw - sr };
	float dw[4] = { sl, st, mid, sr };
	float sx[4] = { 0.0f,
	                DAVE_BUBBLE_CAP_L,
	                DAVE_BUBBLE_CAP_L + DAVE_BUBBLE_TAIL_W,
	                DAVE_BUBBLE_SRC_W - DAVE_BUBBLE_CAP_R };
	float sw[4] = { DAVE_BUBBLE_CAP_L, DAVE_BUBBLE_TAIL_W, msrc, DAVE_BUBBLE_CAP_R };

	float hh = bh * s;
	for (int i = 0; i < 4; ++i) {
		float w = dw[i] * s;
		if (w < 0.5f) continue;
		float px = ax + (dx[i] - ax) * s;
		float py = ay + (by - ay) * s;
		vita2d_draw_texture_part_scale(tex, px, py, sx[i], 0.0f, sw[i],
		                               DAVE_BUBBLE_SRC_H,
		                               w / sw[i], hh / DAVE_BUBBLE_SRC_H);
	}

	/* 文字在气泡主体（不含尾巴那 27px）里居中，跟着气泡一起缩放 */
	if (s > 0.25f) {
		float font_px = BUBBLE_TEXT_PX;
		float tw = text_width(text, font_px);
		/* Keep unusually long/localized lines inside the body without dropping text.
		 * Normal dialogue retains the enlarged size. Measure after rounding too. */
		while (tw > bw - 2.0f * BUBBLE_PAD_X && font_px > 0.5f) {
			font_px -= 0.05f;
			tw = text_width(text, font_px);
		}
		float body_h = bh * (110.0f / DAVE_BUBBLE_SRC_H);
		float tx = bx + (bw - tw) * 0.5f;
		float ty = by + (body_h - 15.0f * font_px) * 0.5f;
		draw_text(ax + (tx - ax) * s, ay + (ty - ay) * s, font_px * s,
		          RGBA8(30, 24, 18, 255), text);
	}
}

static const DaveClip *tut_clip_for(int line) {
	if (s_state == BTUT_DIALOG_DONE) {
		/* 2412 {SHOW_WALLNUT}：原作这一拍是 Mode:"Hand"/Anime:"TalkHanding"，
		 * 双手在胸前捧着不动，坚果由 %HandSlot 挂上去（v248）。 */
		return &DAVE_CLIPS[(line >= 1) ? DAVE_CLIP_HOLD : DAVE_CLIP_BLAH];
	}
	switch (line) {
	case 0:  return &DAVE_CLIPS[DAVE_CLIP_SMALL];
	case 1:  return &DAVE_CLIPS[DAVE_CLIP_MEDIUM];
	case 2:  return &DAVE_CLIPS[DAVE_CLIP_MEDIUM];
	case 3:  return &DAVE_CLIPS[DAVE_CLIP_CRAZY];
	default: return &DAVE_CLIPS[DAVE_CLIP_SMALL];
	}
}

static void tut_dave_draw_frame(const DaveClip *dc, int frame) {
	if (!dc || dc->frames <= 0) return;
	if (frame < 0) frame = 0;
	if (frame >= dc->frames) frame = dc->frames - 1;
	int local = 0, count = 0;
	vita2d_texture *tex = dave_sprite_page(dc,frame,&local,&count);
	if (!tex || count <= 0) return;
	float fw = vita2d_texture_get_width(tex) / (float)count;
	float fh = vita2d_texture_get_height(tex);
	if (fw <= 0.0f || fh <= 0.0f) return;
	float k = DAVE_DRAW_H / fh;   /* 源帧 512 高 -> 屏上 740 */
	vita2d_draw_texture_part_scale(tex, DAVE_DRAW_X, DAVE_DRAW_TOP,
	                               (float)local * fw, 0.0f, fw, fh, k, k);
}

/* v247/v248：2412 的 {SHOW_WALLNUT} —— 戴夫双手捧着坚果给你看。
 * 戴夫没有单独的"握持"姿势：IdleHanding / TalkHanding 与 Idle 在裁切窗内
 * 几乎逐像素同形（diff 只有双手一小块，最大差值 20），捧手本身就是站姿。
 * 原作这一拍亦然—— Talk 配置是 Mode:"Hand"/Anime:"TalkHanding"，
 * 坚果由 %HandSlot 挂上去。所以这里把坚果画进两手之间即可：
 *   手部肤色包围盒中心 ≈ 帧内 (123,408)（各 talk clip 之间波动 < 4px）
 *   屏幕坐标 = DAVE_DRAW_X/TOP + 帧坐标 * (DAVE_DRAW_H / 512) */
#define NUT_CX      195.0f   /* v248 的 186 再右移 9（用户微调） */
#define NUT_CY      465.0f   /* v248 的 498 再上移 33（用户微调） */
#define NUT_SIZE    68.0f    /* 屏上边长，约等于草坪上一株坚果的身高 */
#define NUT_POP     0.35f    /* 弹出用时（easeOutBack，与气泡同一套缓动） */

static vita2d_texture *s_tutorial_nut;

void battle_tutorial_release_art(void) {
    texture_retire_owned(&s_tutorial_nut);
}

static void tut_nut_draw(float age) {
	float s = tut_pop_scale(age / NUT_POP);
	if (s <= 0.001f) return;
	float w = NUT_SIZE * s;
	/* 弹完之后轻轻上下浮一点，像"给你看看" */
	float bob = (age > NUT_POP) ? sinf((age - NUT_POP) * 3.2f) * 3.0f : 0.0f;
	/* v249：用游戏内那株普通坚果（plants_anim/Wallnut/Idle，褐色 73x70/帧），
	 * 走植物绘制通路，和草坪上的坚果同一套动画。height 即弹出后的大小。 */
    if(!s_tutorial_nut){char path[256];
        if(animation_data_path(path,sizeof(path),"assets/game/npc/dave/DaveWallnut.png"))s_tutorial_nut=asset_load_png(path);
        if(s_tutorial_nut)vita2d_texture_set_filters(s_tutorial_nut,SCE_GXM_TEXTURE_FILTER_LINEAR,SCE_GXM_TEXTURE_FILTER_LINEAR);
    }
    vita2d_texture *nut = s_tutorial_nut;
    if(nut){float nh=vita2d_texture_get_height(nut),nw=vita2d_texture_get_width(nut),k=w/nh;
        vita2d_draw_texture_scale(nut,NUT_CX-nw*k*0.5f,NUT_CY-w*0.5f+bob,k,k);
    }else plant_sprite_draw("PlantWallnut",NUT_CX,NUT_CY+w*0.5f+bob,w,(double)age,0,0.0);
}

static void tut_dialog_draw(const Game *w) {
	int dline = (s_line < TUT_DONE_LINES_COUNT) ? s_line : TUT_DONE_LINES_COUNT - 1;
	const char *line = (s_state == BTUT_DIALOG_DONE)
		? TUT_DONE_LINES[dline]
		: TUT_INTRO_LINES[s_line < 0 ? 0 : (s_line < TUT_INTRO_LINES_COUNT ? s_line : TUT_INTRO_LINES_COUNT - 1)];

	float now = s_ui_time;
    (void)w;
	int key = s_state * 100 + s_line;
	if (key != s_draw_key) { s_draw_key = key; s_line_start = now; }
	float age = now - s_line_start;
	if (age < 0.0f) age = 0.0f;

	/* 戴夫：先播本句 talk clip，播完接 Idle 循环 */
	const DaveClip *talk = tut_clip_for(s_line);
	float talk_dur = (talk->fps > 0.0f) ? (float)talk->frames / talk->fps : 0.0f;
	const DaveClip *use = talk;
	int frame = 0;
	if (age < talk_dur) {
		frame = (int)(age * talk->fps);
		if (frame >= talk->frames) frame = talk->frames - 1;
	} else {
		const DaveClip *idle = &DAVE_CLIPS[DAVE_CLIP_IDLE];
		use = idle;
		float ia = age - talk_dur;
		frame = (idle->fps > 0.0f) ? (int)(ia * idle->fps) : 0;
		if (idle->frames > 0) frame %= idle->frames;
	}
	tut_dave_draw_frame(use, frame);
	if (s_state == BTUT_DIALOG_DONE && dline >= 1) tut_nut_draw(age);

	/* 气泡：宽度随台词长度，以尾巴尖为支点弹出 0->1 */
	float tw = text_width(line, BUBBLE_TEXT_PX);
	float bw = tw + 2.0f * BUBBLE_PAD_X;
	if (bw < BUBBLE_MIN_W) bw = BUBBLE_MIN_W;
	float s = tut_pop_scale(age / BUBBLE_POP_TIME);
	tut_draw_bubble(BUBBLE_X, BUBBLE_Y, bw, BUBBLE_H, s, line);
}

void battle_dave_dialog_draw(const char *text, float age, int gift) {
    if (!text) return;
    int holding = gift == DAVE_DIALOG_CACTUS;
    const DaveClip *talk=&DAVE_CLIPS[holding ? DAVE_CLIP_HOLD :
                                   gift==DAVE_DIALOG_FIRE_MUSHROOM ? DAVE_CLIP_CRAZY : DAVE_CLIP_MEDIUM];
    float duration=talk->fps>0 ? (float)talk->frames/talk->fps : 0;
    const DaveClip *clip=talk;
    int frame=(int)(age*talk->fps);
    if(!holding && age>=duration){clip=&DAVE_CLIPS[DAVE_CLIP_IDLE]; frame=clip->frames>0?(int)((age-duration)*clip->fps)%clip->frames:0;}
    tut_dave_draw_frame(clip,frame);
    if(holding)
        plant_sprite_draw("PlantCactus",NUT_CX,NUT_CY+47.8f,115.6f,age,0,0.0f);
    else if(gift==DAVE_DIALOG_FIRE_MUSHROOM)
        plant_sprite_draw("PlantJalaSunShroom",NUT_CX,NUT_CY+35.0f,80.0f,age,0,0.0f);
    float width=text_width(text,BUBBLE_TEXT_PX)+2.0f*BUBBLE_PAD_X;
    if(width<BUBBLE_MIN_W)width=BUBBLE_MIN_W;
    tut_draw_bubble(BUBBLE_X,BUBBLE_Y,width,BUBBLE_H,tut_pop_scale(age/BUBBLE_POP_TIME),text);
}

static void tut_advice_draw(const char *text) {
	float tw = text_width(text, TUT_ADVICE_PX);
	float w = tw + 26.0f;
	float x = 480.0f - w * 0.5f;
	float y = TUT_ADVICE_Y - 8.0f;
	vita2d_draw_rectangle(x, y, w, 30.0f, RGBA8(0, 0, 0, 150));
	vita2d_draw_rectangle(x, y, w, 2.0f, RGBA8(255, 236, 180, 150));
	vita2d_draw_rectangle(x, y + 28.0f, w, 2.0f, RGBA8(255, 236, 180, 150));
	draw_text(480.0f - tw * 0.5f, TUT_ADVICE_Y, TUT_ADVICE_PX,
	          RGBA8(255, 248, 220, 255), text);

}

void battle_tutorial_draw(const Game *w) {
	if (!w || w->state != ST_PLAY) return;
	if(s_guide==GUIDE_PLANT){
		if(!w->card_focus && w->seed_count>0){
			float x=battle_card_x(w,1),y=battle_card_y(w,1),cw=battle_card_width(w),ch=battle_card_height(w);
			unsigned c=RGBA8(255,225,80,245);
			vita2d_draw_rectangle(x,y,cw,2,c);vita2d_draw_rectangle(x,y+ch-2,cw,2,c);
			vita2d_draw_rectangle(x,y,2,ch,c);vita2d_draw_rectangle(x+cw-2,y,2,ch,c);
		}
		tut_advice_draw(w->card_focus?"点击草坪种下植物，抵御僵尸！":"点击左侧的植物卡片，准备种植！");
		return;
	}
	if(s_guide==GUIDE_SUN){tut_advice_draw("点击阳光、摇晃机身或按△收集阳光");return;}
	if(s_state==BTUT_OFF)return;
	switch (s_state) {
	case BTUT_DIALOG_INTRO:
	case BTUT_DIALOG_DONE:
		tut_dialog_draw(w);
		break;
	case BTUT_PICKUP:
		tut_advice_draw(TUT_ADVICE_PICKUP);
		break;
	case BTUT_DIG:
		tut_advice_draw(TUT_ADVICE_DIG);
		break;
	case BTUT_KEEP:
		tut_advice_draw(TUT_ADVICE_KEEP);
		break;
	default:
		break;
	}
}
