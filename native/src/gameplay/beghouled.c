/* beghouled.c —— 宝石迷阵纯逻辑。规则与行号依据见 beghouled.h 头注释。
 * 只依赖标准 C 库，可在 PC 上单测；不碰 vita2d / 场景 / 存档。
 */
#include <string.h>
#include <math.h>
#include "gameplay/beghouled.h"

/* ------------------------------------------------------------------
 * 基础工具
 * ------------------------------------------------------------------ */

static uint32_t bgh_rand(BghState *s) {
	uint32_t x = s->rng;
	if (!x) x = 0x9E3779B9u;
	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	s->rng = x;
	return x;
}

static int bgh_abs(int v) { return v < 0 ? -v : v; }

static int bgh_in(int x, int y) {
	return x >= 0 && x < BGH_COLS && y >= 0 && y < BGH_ROWS;
}

/* 弹坑在匹配语义上等同「空格」：不参与三连，也不让宝石穿过。 */
static int bgh_at(const BghState *s, int x, int y) {
	int g;
	if (!bgh_in(x, y)) return BGH_NONE;
	g = s->cell[x][y].gem;
	if (g == BGH_CRATER) return BGH_NONE;
	return g;
}

/* Challenge.cpp:932-955 —— 只从「连续段最左/最上那一格」起算，避免重复计数。 */
static int bgh_hlen(BghState *s, int x, int y) {
	int g = bgh_at(s, x, y);
	int n;
	if (g < 0 || bgh_at(s, x - 1, y) == g) return 0;
	n = 1;
	while (bgh_at(s, x + n, y) == g) n++;
	return n;
}

static int bgh_vlen(BghState *s, int x, int y) {
	int g = bgh_at(s, x, y);
	int n;
	if (g < 0 || bgh_at(s, x, y - 1) == g) return 0;
	n = 1;
	while (bgh_at(s, x, y + n) == g) n++;
	return n;
}

int bgh_board_has_match(BghState *s) {
	int x, y;
	for (x = 0; x < BGH_COLS; x++)
		for (y = 0; y < BGH_ROWS; y++)
			if (bgh_hlen(s, x, y) >= 3 || bgh_vlen(s, x, y) >= 3)
				return 1;
	return 0;
}

/* ------------------------------------------------------------------
 * 交换 / 旋转的有效性
 * ------------------------------------------------------------------ */

/* Challenge.cpp:643-664。原版只挡越界与弹坑，这里额外要求相邻，
 * 因为公开 API 允许任意两个坐标（拖拽路径已经保证了相邻，补一道更稳）。 */
static int bgh_valid_swap(BghState *s, int x1, int y1, int x2, int y2) {
	int a, b, ok;
	if (!bgh_in(x1, y1) || !bgh_in(x2, y2)) return 0;
	if (bgh_abs(x1 - x2) + bgh_abs(y1 - y2) != 1) return 0;
	if (bgh_at(s, x1, y1) < 0 || bgh_at(s, x2, y2) < 0) return 0;
	a = s->cell[x1][y1].gem;
	b = s->cell[x2][y2].gem;
	if (a == b) return 0;
	s->cell[x1][y1].gem = (int8_t)b;
	s->cell[x2][y2].gem = (int8_t)a;
	ok = bgh_board_has_match(s);
	s->cell[x1][y1].gem = (int8_t)a;
	s->cell[x2][y2].gem = (int8_t)b;
	return ok;
}

static int bgh_twist_valid(const BghState *s, int x, int y) {
	if (x < 0 || x >= BGH_COLS - 1 || y < 0 || y >= BGH_ROWS - 1) return 0;
	return bgh_at(s, x, y) >= 0 && bgh_at(s, x + 1, y) >= 0 &&
	       bgh_at(s, x, y + 1) >= 0 && bgh_at(s, x + 1, y + 1) >= 0;
}

/* 顺时针旋转 2x2。依据 Challenge.cpp:596-630 BeghouledTwistMouseDown 里
 * 四株植物的实际移动（左上->右上、右上->右下、右下->左下、左下->左上）。
 *
 * 注意：同文件 :556-579 的 BeghouledTwistMoveCausesMatch 用的排列是
 *   [右下 左上 / 右上 左下]，与实际移动并不一致（开源重实现里的错位）。
 * 这里以「玩家看到的转动方向」为准，判定与生效共用同一个 bgh_twist_apply，
 * 不会出现「判定说能消、转完却没消」。 */
static void bgh_twist_apply(BghState *s, int x, int y) {
	int a = s->cell[x][y].gem;         /* 左上 */
	int b = s->cell[x + 1][y].gem;     /* 右上 */
	int c = s->cell[x][y + 1].gem;     /* 左下 */
	int d = s->cell[x + 1][y + 1].gem; /* 右下 */
	s->cell[x][y].gem = (int8_t)c;
	s->cell[x + 1][y].gem = (int8_t)a;
	s->cell[x][y + 1].gem = (int8_t)d;
	s->cell[x + 1][y + 1].gem = (int8_t)b;
}

static void bgh_twist_restore(BghState *s, int x, int y,
                              int a, int b, int c, int d) {
	s->cell[x][y].gem = (int8_t)a;
	s->cell[x + 1][y].gem = (int8_t)b;
	s->cell[x][y + 1].gem = (int8_t)c;
	s->cell[x + 1][y + 1].gem = (int8_t)d;
}

static int bgh_twist_makes_match(BghState *s, int x, int y) {
	int a, b, c, d, ok;
	if (!bgh_twist_valid(s, x, y)) return 0;
	a = s->cell[x][y].gem;
	b = s->cell[x + 1][y].gem;
	c = s->cell[x][y + 1].gem;
	d = s->cell[x + 1][y + 1].gem;
	bgh_twist_apply(s, x, y);
	ok = bgh_board_has_match(s);
	bgh_twist_restore(s, x, y, a, b, c, d);
	return ok;
}

/* 找出第一个可行移动；out 可为 NULL（只判存在性）。 */
static int bgh_find_move(BghState *s, int *ox1, int *oy1, int *ox2, int *oy2) {
	int x, y;
	if (ox1) { *ox1 = *oy1 = *ox2 = *oy2 = -1; }
	for (y = 0; y < BGH_ROWS; y++) {
		for (x = 0; x < BGH_COLS; x++) {
			if (s->mode == BGH_MODE_TWIST) {
				if (bgh_twist_makes_match(s, x, y)) {
					if (ox1) { *ox1 = x; *oy1 = y; *ox2 = x; *oy2 = y; }
					return 1;
				}
			} else {
				if (x + 1 < BGH_COLS && bgh_valid_swap(s, x, y, x + 1, y)) {
					if (ox1) { *ox1 = x; *oy1 = y; *ox2 = x + 1; *oy2 = y; }
					return 1;
				}
				if (y + 1 < BGH_ROWS && bgh_valid_swap(s, x, y, x, y + 1)) {
					if (ox1) { *ox1 = x; *oy1 = y; *ox2 = x; *oy2 = y + 1; }
					return 1;
				}
			}
		}
	}
	return 0;
}

int bgh_has_possible_move(BghState *s) {
	return bgh_find_move(s, 0, 0, 0, 0);
}

/* ------------------------------------------------------------------
 * 棋盘生成 / 下落 / 补齐
 * ------------------------------------------------------------------ */

/* Challenge.cpp:973-1018 —— 逐格试 6 种宝石，把所有「不会立刻凑出三连」
 * 的种类放进候选，再等概率抽一个。allow=1 时允许新宝石直接造成三连
 * （原版在连锁进行中会用这个开关让级联继续）。 */
static int bgh_pick_gem(BghState *s, int x, int y, int allow) {
	int cand[BGH_KINDS];
	int n = 0, k;
	for (k = 0; k < BGH_KINDS; k++) {
		s->cell[x][y].gem = (int8_t)k;
		if (allow || !bgh_board_has_match(s)) cand[n++] = k;
	}
	s->cell[x][y].gem = BGH_NONE;
	if (n <= 0) return (int)(bgh_rand(s) % BGH_KINDS);
	return cand[bgh_rand(s) % (uint32_t)n];
}

static void bgh_fill_holes(BghState *s, int allow) {
	int x, y;
	for (x = 0; x < BGH_COLS; x++) {
		for (y = 0; y < BGH_ROWS; y++) {
			if (s->cell[x][y].gem == BGH_NONE) {
				s->cell[x][y].gem = (int8_t)bgh_pick_gem(s, x, y, allow);
                s->cell[x][y].hp=0; s->cell[x][y].attack_t=0; s->cell[x][y].fire_t=0;
				/* 新宝石从棋盘上沿落入，渲染层在 FALL 相位据此插值。 */
				s->cell[x][y].fall_rows = (int8_t)(y + 1);
			}
		}
	}
}

static void bgh_clear_anim(BghState *s) {
	int x, y;
	for (x = 0; x < BGH_COLS; x++)
		for (y = 0; y < BGH_ROWS; y++) {
			s->cell[x][y].fall_rows = 0;
			s->cell[x][y].swap_dx = 0;
			s->cell[x][y].swap_dy = 0;
			s->cell[x][y].flash = 0;
		}
}

static void bgh_wipe_gems(BghState *s) {
	int x, y;
	for (x = 0; x < BGH_COLS; x++)
		for (y = 0; y < BGH_ROWS; y++)
			if (s->cell[x][y].gem != BGH_CRATER)
				s->cell[x][y].gem = BGH_NONE;
}

/* Challenge.cpp:1071-1088 —— 补洞后若整个棋盘无解就重填（最多几次），
 * 保证玩家永远不会一进来就卡死。allow 来自「当前是否还有匹配」。 */
static void bgh_populate(BghState *s) {
	int allow = bgh_board_has_match(s) ? 1 : 0;
	int attempt;
	for (attempt = 0; attempt < 4; attempt++) {
		bgh_fill_holes(s, allow);
		if (bgh_has_possible_move(s)) return;
		bgh_wipe_gems(s);
	}
	/* 极端兜底：仍无解就接受当前棋盘（NO_MOVES 相位会自动洗牌）。 */
	bgh_fill_holes(s, 1);
}

/* Challenge.cpp:768-801 —— 每列自底向上压实；弹坑把列切成互不穿透的段。 */
static void bgh_fall(BghState *s) {
	int x, y;
	for (x = 0; x < BGH_COLS; x++) {
		int write = BGH_ROWS - 1;
		for (y = BGH_ROWS - 1; y >= 0; y--) {
            if (s->cell[x][y].gem == BGH_CRATER) continue;
			if (s->cell[x][y].gem >= 0) {
                while(write>y && s->cell[x][write].gem==BGH_CRATER)--write;
				if (write != y) {
					s->cell[x][write] = s->cell[x][y];
					s->cell[x][write].fall_rows = (int8_t)(write - y);
					s->cell[x][y].gem = BGH_NONE;
					s->cell[x][y].fall_rows = 0;
				}
				write--;
			}
		}
	}
}

static void bgh_new_board(BghState *s) {
	int attempt;
	bgh_clear_anim(s);
	for (attempt = 0; attempt < 48; attempt++) {
		bgh_fill_holes(s, 0);
		if (bgh_has_possible_move(s)) return;
		bgh_wipe_gems(s);
	}
}

static void bgh_shuffle(BghState *s) {
	bgh_wipe_gems(s);
	bgh_clear_anim(s);
	bgh_populate(s);
	s->hint_on = 0;
	s->ev |= BGH_EV_SHUFFLE;
}

/* ------------------------------------------------------------------
 * 消除与计分
 * ------------------------------------------------------------------ */

/* Challenge.cpp:891-896 —— aNumSuns = len-2 + 本次移动已完成的匹配数，
 * 5 连以上再 +2，最后钳到 1..5。 */
static int bgh_suns_for(int len, int chain) {
	int n = len - 2 + chain;
	if (len >= 5) n += 2;
	if (n < 1) n = 1;
	if (n > 5) n = 5;
	return n;
}

static void bgh_mark_run(int x, int y, int len, int horizontal,
                         unsigned char mark[BGH_COLS][BGH_ROWS]) {
	int i;
	for (i = 0; i < len; i++)
		mark[horizontal ? x + i : x][horizontal ? y : y + i] = 1;
}

/* Challenge.cpp:908-929 —— 横竖分别计分（十字形算两处匹配，与原版一致）。 */
static int bgh_clear_matches(BghState *s) {
	unsigned char mark[BGH_COLS][BGH_ROWS];
	int x, y, hl, vl, cleared = 0, suns = 0, found = 0;
	memset(mark, 0, sizeof(mark));

	for (y = 0; y < BGH_ROWS; y++) {
		for (x = 0; x < BGH_COLS; x++) {
			hl = bgh_hlen(s, x, y);
			if (hl >= 3) {
				bgh_mark_run(x, y, hl, 1, mark);
				s->score++;
				suns += bgh_suns_for(hl, s->matches_this_move);
				s->matches_this_move++;
				found = 1;
			}
			vl = bgh_vlen(s, x, y);
			if (vl >= 3) {
				bgh_mark_run(x, y, vl, 0, mark);
				s->score++;
				suns += bgh_suns_for(vl, s->matches_this_move);
				s->matches_this_move++;
				found = 1;
			}
		}
	}
	if (!found) return 0;

	for (x = 0; x < BGH_COLS; x++)
		for (y = 0; y < BGH_ROWS; y++)
			if (mark[x][y] && s->cell[x][y].gem >= 0) {
				s->cell[x][y].gem = BGH_NONE;
				s->cell[x][y].flash = 1;
				cleared++;
			}

	suns *= 25; /* Each original SUN_NORMAL coin is worth 25. */
	s->sun += suns;
	s->ev |= BGH_EV_MATCH;
	s->ev_gems = cleared;
	s->ev_suns = suns;
	/* Challenge.cpp:883-888：到 75 分立刻掉奖励，分数封顶。 */
	if (s->score >= BGH_WIN_SCORE) {
		s->score = BGH_WIN_SCORE;
		s->win = 1;
		s->phase = BGH_PHASE_WIN;
		s->phase_t = 0.0f;
		s->hint_on = 0;
		s->ev |= BGH_EV_WIN;
	}
	return cleared;
}

/* ------------------------------------------------------------------
 * 相位机
 * ------------------------------------------------------------------ */

static void bgh_set_phase(BghState *s, int phase, float sec) {
	s->phase = phase;
	s->phase_len = sec;
	s->phase_t = sec;
}

static void bgh_check_stuck(BghState *s) {
	if (s->phase != BGH_PHASE_IDLE || s->win) return;
	if (!bgh_has_possible_move(s)) {
		s->hint_on = 0;
		bgh_set_phase(s, BGH_PHASE_NO_MOVES, BGH_STUCK_SEC);
	}
}

/* 僵尸吃掉一株植物留下弹坑（Challenge.cpp:2124-2140 ZombieAtePlant）。
 * 弹坑是死格：不参与匹配、不参与下落、不补新宝石，直到花 200 阳光清除。 */
static float bgh_health(const BghState *s,int gem){
 return gem==4 ? (s->upgrades[BGH_BUY_TALLNUT]?8000.0f:4000.0f) :300.0f;
}
static void bgh_hurt(BghEnemy *z,float damage){
 float blocked=fminf(z->armor,damage);z->armor-=blocked;z->hp-=damage-blocked;
 if(z->hp<=0){z->dead=0.001f;z->anim=0;z->eating=0;}
}
static void bgh_shoot(BghState *s,int kind,float x,float y,float vx,float vy,float life){
 for(int i=0;i<BGH_SHOTS;++i)if(!s->shots[i].used){
  s->shots[i]=(BghShot){1,kind,x,y,vx,vy,life};return;
 }
}
/* Real enemies replace the old timer that randomly destroyed a board cell.
 * Coordinates are measured in board cells, independent of display scaling. */
static void bgh_combat(BghState *s,float dt){
 if(s->lost||s->win)return;
 s->combat_t+=dt;s->spawn_t-=dt;
 if(s->combat_t>=15 && s->spawn_t<=0){
  for(int i=0;i<BGH_ENEMIES;++i)if(!s->enemy[i].used){
   int kind=s->spawn_count>7?(int)(bgh_rand(s)%3):s->spawn_count>2?(int)(bgh_rand(s)%2):0;
   s->enemy[i]=(BghEnemy){.used=1,.row=(int)(bgh_rand(s)%BGH_ROWS),.kind=kind,
       .generation=++s->generation,.x=8.7f,.hp=200,.armor=kind==1?370:kind==2?1100:0};
   ++s->spawn_count;s->spawn_t=fmaxf(4.0f,12.0f-s->combat_t/45.0f);break;
  }
 }
 for(int x=0;x<BGH_COLS;++x)for(int y=0;y<BGH_ROWS;++y){
  BghCell *p=&s->cell[x][y];if(p->gem<0)continue;
  if(p->hp<=0)p->hp=bgh_health(s,p->gem);
  p->attack_t-=dt;p->fire_t=fmaxf(0,p->fire_t-dt);
  if(s->phase==BGH_PHASE_SWAP||s->phase==BGH_PHASE_CLEAR||s->phase==BGH_PHASE_FALL)continue;
  if(p->gem==4||p->attack_t>0)continue;
  int target=-1;float best=1000;
  for(int i=0;i<BGH_ENEMIES;++i){BghEnemy *z=&s->enemy[i];
   if(!z->used||z->dead)continue;
   float dx=z->x-(x+0.5f),dy=z->row-y;
   float d=dx*dx+dy*dy;
   if(p->gem==2){if(z->armor>0&&z->kind==2&&d<9&&d<best){target=i;best=d;}}
   else if(p->gem==1){if(d<best){target=i;best=d;}}
   else if(z->row==y&&dx>=0&&dx<(p->gem==0?(s->upgrades[1]?4.5f:3.0f):10.0f)&&dx<best){target=i;best=dx;}
  }
  if(target<0)continue;
  p->fire_t=0.45f;p->attack_t=p->gem==2?15.0f:1.5f;
  if(p->gem==2){s->enemy[target].armor=0;continue;}
  float cx=x+0.5f,cy=y+0.5f;
  if(p->gem==1){
   static const float vx[5]={-4,0,0,2.83f,2.83f},vy[5]={0,-4,4,-2.83f,2.83f};
   for(int k=0;k<5;++k)bgh_shoot(s,3,cx,cy,vx[k],vy[k],3);
  }else if(p->gem==0&&s->upgrades[1]){
   for(int i=0;i<BGH_ENEMIES;++i){BghEnemy *z=&s->enemy[i];
    if(z->used&&!z->dead&&z->row==y&&z->x>=cx&&z->x<=cx+4.5f)bgh_hurt(z,20);
   }
   bgh_shoot(s,4,cx,cy,6,0,0.7f);
  }else{
   int kind=p->gem==0?2:p->gem==3?1:0;
   bgh_shoot(s,kind,cx,cy,5,0,p->gem==0?0.6f:2.2f);
   if(p->gem==5&&s->upgrades[0])bgh_shoot(s,kind,cx-0.30f,cy,5,0,2.3f);
  }
 }
 for(int i=0;i<BGH_SHOTS;++i){BghShot *p=&s->shots[i];if(!p->used)continue;
  float ox=p->x,oy=p->y;p->x+=p->vx*dt;p->y+=p->vy*dt;p->life-=dt;
  if(p->life<=0||p->x<-.6f||p->x>9||p->y<0||p->y>5){p->used=0;continue;}
  if(p->kind==4)continue;
  int hit=-1;float nearest=2;
  float dx=p->x-ox,dy=p->y-oy,l=dx*dx+dy*dy;
  for(int j=0;j<BGH_ENEMIES;++j){BghEnemy *z=&s->enemy[j];if(!z->used||z->dead)continue;
   float t=l>0?((z->x-ox)*dx+(z->row+0.5f-oy)*dy)/l:0;t=fmaxf(0,fminf(1,t));
   float ex=ox+dx*t-z->x,ey=oy+dy*t-(z->row+0.5f);
   if(ex*ex+ey*ey<0.12f&&t<nearest){hit=j;nearest=t;}
  }
  if(hit>=0){bgh_hurt(&s->enemy[hit],20);if(p->kind==1)s->enemy[hit].slow=10;p->used=0;}
 }
 for(int i=0;i<BGH_ENEMIES;++i){BghEnemy *z=&s->enemy[i];if(!z->used)continue;
  z->anim+=dt;if(z->dead){z->dead+=dt;if(z->dead>4)z->used=0;continue;}
  z->slow=fmaxf(0,z->slow-dt);int col=(int)floorf(z->x-0.2f);
  BghCell *p=col>=0&&col<BGH_COLS?&s->cell[col][z->row]:0;
  int eating=p&&p->gem>=0&&s->phase!=BGH_PHASE_SWAP&&s->phase!=BGH_PHASE_FALL;
  if(eating!=z->eating){z->eating=eating;z->anim=0;}
  if(eating){
   if(p->hp<=0)p->hp=bgh_health(s,p->gem);
   p->hp-=100*dt*(z->slow>0?.5f:1);
   if(p->hp<=0){p->gem=BGH_CRATER;p->flash=0;++s->craters;s->ev|=BGH_EV_ZOMBIE;}
  }else z->x-=0.23f*dt*(z->slow>0?.5f:1);
  if(z->x<0 && s->mower[z->row]==0){s->mower[z->row]=1;s->mower_x[z->row]=-.5f;}
  if(z->x<-.7f){s->lost=1;return;}
 }
 for(int row=0;row<BGH_ROWS;++row)if(s->mower[row]==1){
  s->mower_x[row]+=7*dt;
  for(int i=0;i<BGH_ENEMIES;++i){BghEnemy *z=&s->enemy[i];
   if(z->used&&!z->dead&&z->row==row&&fabsf(z->x-s->mower_x[row])<.8f)bgh_hurt(z,10000);
  }
  if(s->mower_x[row]>9)s->mower[row]=2;
 }
}

void bgh_update(BghState *s, float dt) {
	s->ev = 0;
	s->ev_gems = 0;
	s->ev_suns = 0;
	if (s->phase == BGH_PHASE_WIN || s->lost) return;
	if (dt < 0.0f) dt = 0.0f;
	if (dt > 0.25f) dt = 0.25f;   /* 掉帧时不让相位一帧跳完 */

	if (s->hint_t > 0.0f) {
		s->hint_t -= dt;
		if (s->hint_t <= 0.0f) s->hint_on = 0;
	}
	if (s->bad_t > 0.0f) s->bad_t -= dt;

	if (s->phase == BGH_PHASE_IDLE) {
		s->idle_t += dt;
		if (s->idle_t >= BGH_HINT_SEC) {
			bgh_hint_now(s);
			s->idle_t = 0.0f;
		}
	}

    bgh_combat(s,dt);
    if(s->lost)return;
	if (s->phase_t > 0.0f) {
		s->phase_t -= dt;
		if (s->phase_t > 0.0f) return;
		s->phase_t = 0.0f;
	}

	switch (s->phase) {
	case BGH_PHASE_SWAP:
		bgh_clear_anim(s);
		if (bgh_clear_matches(s) > 0) {
			if (!s->win) bgh_set_phase(s, BGH_PHASE_CLEAR, 0.22f);
		} else {
			s->matches_this_move = 0;
			bgh_set_phase(s, BGH_PHASE_IDLE, 0.0f);
			bgh_check_stuck(s);
		}
		break;
	case BGH_PHASE_CLEAR:
		bgh_fall(s);
		bgh_populate(s);
		bgh_set_phase(s, BGH_PHASE_FALL, 0.30f);
		break;
	case BGH_PHASE_FALL:
		/* 补齐后又凑出三连 = 连锁。必须在这里真的结算一次消除再进 CLEAR，
		 * 否则棋盘会带着现成三连在 CLEAR <-> FALL 之间无限空转（分数不再涨，
		 * 也永远回不到 IDLE）。matches_this_move 继续累加，连锁多产阳光。 */
		if (bgh_board_has_match(s)) {
			bgh_clear_anim(s);
			if (bgh_clear_matches(s) > 0 && !s->win)
				bgh_set_phase(s, BGH_PHASE_CLEAR, 0.22f);
			else if (!s->win) {
				s->matches_this_move = 0;
				bgh_set_phase(s, BGH_PHASE_IDLE, 0.0f);
				bgh_check_stuck(s);
			}
		} else {
			bgh_clear_anim(s);
			s->matches_this_move = 0;
			bgh_set_phase(s, BGH_PHASE_IDLE, 0.0f);
			bgh_check_stuck(s);
		}
		break;
	case BGH_PHASE_NO_MOVES:
		/* Challenge.cpp:1616-1620：无解提示 5 秒后闪屏洗牌。 */
		bgh_shuffle(s);
		bgh_set_phase(s, BGH_PHASE_FALL, 0.30f);
		break;
	default:
		break;
	}
}

/* ------------------------------------------------------------------
 * 玩家操作
 * ------------------------------------------------------------------ */

static void bgh_bad(BghState *s, int x, int y) {
	s->bad_x = x;
	s->bad_y = y;
	s->bad_t = 0.35f;
	s->ev |= BGH_EV_BAD;
}

static void bgh_begin_move(BghState *s) {
	s->sel_set = 0;
	s->hint_on = 0;
	s->idle_t = 0.0f;
	s->total_moves++;
	bgh_set_phase(s, BGH_PHASE_SWAP, 0.18f);
}

int bgh_try_swap(BghState *s, int x1, int y1, int x2, int y2) {
	if (s->mode != BGH_MODE_SWAP || s->win || s->lost || s->phase != BGH_PHASE_IDLE) return 0;
	if (!bgh_valid_swap(s, x1, y1, x2, y2)) {
		bgh_bad(s, x1, y1);
		return 0;
	}
	bgh_clear_anim(s);
    BghCell tmp=s->cell[x1][y1];s->cell[x1][y1]=s->cell[x2][y2];s->cell[x2][y2]=tmp;
	s->cell[x1][y1].swap_dx = (int8_t)(x1 - x2);
	s->cell[x1][y1].swap_dy = (int8_t)(y1 - y2);
	s->cell[x2][y2].swap_dx = (int8_t)(x2 - x1);
	s->cell[x2][y2].swap_dy = (int8_t)(y2 - y1);
	bgh_begin_move(s);
	return 1;
}

int bgh_try_twist(BghState *s, int x, int y) {
	if (s->mode != BGH_MODE_TWIST || s->win || s->lost || s->phase != BGH_PHASE_IDLE) return 0;
	if (!bgh_twist_makes_match(s, x, y)) {
		bgh_bad(s, x, y);
		return 0;
	}
	bgh_clear_anim(s);
    BghCell a=s->cell[x][y],b=s->cell[x+1][y],c=s->cell[x][y+1],d=s->cell[x+1][y+1];
    s->cell[x][y]=c;s->cell[x+1][y]=a;s->cell[x][y+1]=d;s->cell[x+1][y+1]=b;
	/* 新位置的宝石从旧位置滑过来 */
	s->cell[x][y].swap_dx = 0;
	s->cell[x][y].swap_dy = -1;        /* 来自 (x, y+1) */
	s->cell[x + 1][y].swap_dx = 1;
	s->cell[x + 1][y].swap_dy = 0;     /* 来自 (x, y) */
	s->cell[x][y + 1].swap_dx = -1;
	s->cell[x][y + 1].swap_dy = 0;     /* 来自 (x+1, y+1) */
	s->cell[x + 1][y + 1].swap_dx = 0;
	s->cell[x + 1][y + 1].swap_dy = 1; /* 来自 (x+1, y) */
	bgh_begin_move(s);
	return 1;
}

void bgh_hint_now(BghState *s) {
	int x1, y1, x2, y2;
	if (bgh_find_move(s, &x1, &y1, &x2, &y2)) {
		s->hint_on = 1;
		s->hint_t = 3.0f;
		s->hint_x1 = x1;
		s->hint_y1 = y1;
		s->hint_x2 = x2;
		s->hint_y2 = y2;
	} else {
		s->hint_on = 0;
	}
}

int bgh_cost(int item) {
	switch (item) {
	case BGH_BUY_REPEATER: return BGH_COST_REPEATER;
	case BGH_BUY_FUME:     return BGH_COST_FUME;
	case BGH_BUY_TALLNUT:  return BGH_COST_TALLNUT;
	case BGH_BUY_SHUFFLE:  return BGH_COST_SHUFFLE;
	case BGH_BUY_CRATER:   return BGH_COST_CRATER;
	default: return -1;
	}
}

int bgh_buy(BghState *s, int item) {
	int cost = bgh_cost(item);
	int x, y;
	if (s->score==0 || s->win || s->lost || cost < 0 || s->sun < cost) return 0;

	if (item <= BGH_BUY_TALLNUT) {
		if (s->upgrades[item]) return 0;
        s->upgrades[item] = 1;
        if(item==BGH_BUY_TALLNUT)for(int x=0;x<BGH_COLS;++x)for(int y=0;y<BGH_ROWS;++y)
            if(s->cell[x][y].gem==4)s->cell[x][y].hp=8000;
		s->sun -= cost;
		s->ev |= BGH_EV_BUY;
		return 1;
	}
	/* 洗牌 / 清坑在动画途中禁用（Challenge.cpp:3537-3547 / 3615-3626）。 */
	if (s->phase == BGH_PHASE_SWAP || s->phase == BGH_PHASE_CLEAR ||
	    s->phase == BGH_PHASE_FALL) return 0;

	if (item == BGH_BUY_SHUFFLE) {
		s->sun -= cost;
		bgh_shuffle(s);
		bgh_set_phase(s, BGH_PHASE_FALL, 0.30f);
		s->ev |= BGH_EV_BUY;
		return 1;
	}
	if (item == BGH_BUY_CRATER) {
		if (s->craters <= 0) return 0;
		for (x = 0; x < BGH_COLS; x++)
			for (y = 0; y < BGH_ROWS; y++)
				if (s->cell[x][y].gem == BGH_CRATER) {
					s->cell[x][y].gem = BGH_NONE;
					s->craters--;
					s->sun -= cost;
					bgh_fall(s);
					bgh_populate(s);
					bgh_set_phase(s, BGH_PHASE_FALL, 0.30f);
					s->ev |= BGH_EV_BUY;
					return 1;
				}
		return 0;
	}
	return 0;
}

/* ------------------------------------------------------------------
 * 初始化与渲染查询
 * ------------------------------------------------------------------ */

void bgh_init(BghState *s, int mode, uint32_t seed) {
	memset(s, 0, sizeof(*s));
	s->mode = (mode == BGH_MODE_TWIST) ? BGH_MODE_TWIST : BGH_MODE_SWAP;
	s->rng = seed ? seed : 0x12345678u;
	s->phase = BGH_PHASE_IDLE;
	{
		int x, y;
		for (x = 0; x < BGH_COLS; x++)
			for (y = 0; y < BGH_ROWS; y++)
				s->cell[x][y].gem = BGH_NONE;
	}
	bgh_new_board(s);
}

int bgh_cell_gem(const BghState *s, int x, int y) {
	if (!bgh_in(x, y)) return BGH_NONE;
	return s->cell[x][y].gem;
}

const char *bgh_gem_plant(int gem, const int upgrades[3]) {
	/* 必须是 plant_idle_catalog.h / TD_PLANTS.saveName 的完整名字。
	 * v159 初版这里写的是 plants_anim/ 的目录短名（"PuffShroom"），
	 * 但 plant_sprite_draw() 是按 saveName 查表，结果恒不命中，
	 * 宝石实际一直掉到卡面级。2026-11-09 按「只用已有素材」修正。 */
	static const char *const kBase[BGH_KINDS] = {
		"PlantPuffShroom", "PlantStarfruit", "PlantMagnetsShroom",
		"PlantSnowPea", "PlantWallnut", "PlantPeaShooterSingle"
	};
	if (gem < 0 || gem >= BGH_KINDS) return 0;
	if (upgrades) {
		/* 原版把整盘对应种子换成升级植物（Challenge.cpp:3571-3611），
		 * 匹配身份不变、只是外观升级；这里按工程已有的烘焙素材映射。 */
		if (gem == 0 && upgrades[BGH_BUY_FUME]) return "PlantFumeShroom";
		if (gem == 4 && upgrades[BGH_BUY_TALLNUT]) return "PlantTallnut";
		if (gem == 5 && upgrades[BGH_BUY_REPEATER]) return "PlantPeaShooter";
	}
	return kBase[gem];
}

const char *bgh_gem_card(int gem, const int upgrades[3]) {
	static const char *const kBase[BGH_KINDS] = {
		"PlantPuffShroom", "PlantStarfruit", "PlantMagnetsShroom",
		"PlantSnowPea", "PlantWallnut", "PlantPeaShooterSingle"
	};
	if (gem < 0 || gem >= BGH_KINDS) return 0;
	if (upgrades) {
		if (gem == 0 && upgrades[BGH_BUY_FUME]) return "PlantFumeShroom";
		if (gem == 4 && upgrades[BGH_BUY_TALLNUT]) return "PlantTallnut";
		if (gem == 5 && upgrades[BGH_BUY_REPEATER]) return "PlantPeaShooter";
	}
	return kBase[gem];
}

/* 只用于「已有素材没取到」时的诊断文本，不拿来当宝石图案。 */
const char *bgh_gem_label(int gem, const int upgrades[3]) {
	static const char *const kBase[BGH_KINDS] = {
		"小喷菇", "杨桃", "磁力菇", "寒冰射手", "坚果墙", "豌豆射手"
	};
	if (gem < 0 || gem >= BGH_KINDS) return "";
	if (upgrades) {
		if (gem == 0 && upgrades[BGH_BUY_FUME]) return "大喷菇";
		if (gem == 4 && upgrades[BGH_BUY_TALLNUT]) return "高坚果";
		if (gem == 5 && upgrades[BGH_BUY_REPEATER]) return "双发射手";
	}
	return kBase[gem];
}

/* v159 初版这里有一个程序色值函数，用 6 个程序色块 + 中文名当宝石的
 * 第三级兜底。用户 2026-11-09 明确「要用已经有的素材」，已删除。
 * 现在宝石只走 plants_anim 的 idle 帧 / plant_cards_original.png 卡面；
 * 两者都取不到时由场景画明确的「缺素材」占位，不伪造美术资源。 */
