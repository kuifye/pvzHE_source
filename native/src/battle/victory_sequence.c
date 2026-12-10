#include "victory_sequence.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
float victory_launch_time(const VictorySequence *v,int row,int rows){int order=0;for(int r=rows-1;r>row;r--)if(v->available & (1u<<r))order++;return v->collect_time+VICTORY_MOWER_DELAY+order*VICTORY_INTERVAL;}
void victory_start(VictorySequence *v, unsigned mower_mask, int rows,
                   const char *plant, float x, float y) {
    memset(v, 0, sizeof(*v));
    if (rows < 0) rows = 0;
    if (rows > 6) rows = 6;
    v->available = mower_mask & ((1u << rows) - 1u);
    if (!plant || !*plant) v->kind = VICTORY_BAG;
    else if (!strcmp(plant, "@SILVER_SUNFLOWER")) v->kind = VICTORY_SILVER_SUNFLOWER;
    else if (!strcmp(plant, "@CARKEY")) v->kind = VICTORY_CARKEY;
    else if (!strncmp(plant, "@PAPER", 6)) v->kind = VICTORY_NOTE;
    else v->kind = VICTORY_CARD;
    if (v->kind != VICTORY_BAG) snprintf(v->plant, sizeof(v->plant), "%s", plant);
    v->spawn_x = x;
    v->spawn_y = y;
}
/* v286：主卡之外再挂几张「背后露边」的卡。plants[0] 就是主卡，跳过；
 * 重复项也跳过（奖励表理论上已经去过重，这里再兜一层）。 */
void victory_set_extra(VictorySequence *v,const char *const *plants,int count){
	if(!v||!plants||count<=0)return;
	if(v->kind!=VICTORY_CARD)return;
	v->extra_count=0;
	for(int i=0;i<count && v->extra_count<VICTORY_EXTRA_MAX;i++){
		const char *p=plants[i];
		if(!p||!*p)continue;
		if(p[0]=='@')continue;                  /* 道具奖励不画成植物卡 */
		if(!strcmp(p,v->plant))continue;
		int dup=0;
		for(int k=0;k<v->extra_count;k++)
			if(!strcmp(v->extra[k],p)){dup=1;break;}
		if(dup)continue;
		snprintf(v->extra[v->extra_count],sizeof(v->extra[0]),"%s",p);
		v->extra_count++;
	}
}
/* v228：点击只启动奖励动画，不再当场加钱 —— 钱袋的 50 元由
 * victory_bag_credit() 在金币全部飞回袋口后才返回（见头文件）。 */
int victory_collect(VictorySequence *v,float time){if(v->collected)return 0;v->collected=1;v->collect_time=time;return 0;}
int victory_bag_credit(VictorySequence *v,float time){
	if(!v||v->kind!=VICTORY_BAG||!v->collected||v->bag_credited)return 0;
	if(time-v->collect_time<VICTORY_BAG_TOTAL_T)return 0;
	v->bag_credited=1;
	return VICTORY_BAG_VALUE;
}
int victory_update(VictorySequence *v,float time,int rows,unsigned *newly_launched){int credit=0;*newly_launched=0;if(!v->collected)return 0;for(int r=0;r<rows&&r<6;r++){unsigned bit=1u<<r;float t;if(!(v->available&bit))continue;t=victory_launch_time(v,r,rows);if(time>=t && !(v->launched&bit)){v->launched|=bit;*newly_launched|=bit;}if(time>=t+VICTORY_FLIGHT && !(v->credited&bit)){v->credited|=bit;credit+=VICTORY_MOWER_VALUE;}}return credit;}

/* v227：钱袋喷币。散开段 ease-out 三次，回飞段与 Coin.flying=1 完全一致
 * （1 秒、1-(1-q)^3，见 battle_world.c 的金币拾取分支）。 */
int victory_bag_coin(const VictorySequence *v,float time,int i,float end_x,float end_y,float radius,float *x,float *y){
	if(!v||v->kind!=VICTORY_BAG||!v->collected)return 0;
	if(i<0||i>=VICTORY_BAG_COIN_COUNT)return 0;
	float e=time-v->collect_time;
	float total=VICTORY_BAG_TOTAL_T;
	if(e<0.0f||e>=total)return 0;
	/* 正上方为 0°，五枚均分整段扇形：-65° / -32.5° / 0° / +32.5° / +65°。 */
	float deg=-VICTORY_BAG_SPREAD_DEG*0.5f
	          +VICTORY_BAG_SPREAD_DEG*(float)i/(float)(VICTORY_BAG_COIN_COUNT-1);
	float rad=deg*3.14159265f/180.0f;
	/* 散开基点钉在**点击那一刻**的袋口（v->spawn_*），不跟袋子走：
	 * 钱袋在这 1.6 秒里正在往屏幕中心上移并放大，若跟着它算，扇形会被
	 * 拖成斜的。回飞终点用调用方传进来的 end_x/end_y（v234 起是屏幕下方
	 * 的钱袋 UI，不再是钱袋本体）。 */
	float sx0=v->spawn_x,sy0=v->spawn_y-VICTORY_BAG_COIN_RISE;
	float q=e/VICTORY_BAG_SPREAD_T;
	if(q>1.0f)q=1.0f;
	float spread=1.0f-(1.0f-q)*(1.0f-q)*(1.0f-q);
	float px=sx0+sinf(rad)*radius*spread;
	float py=sy0-cosf(rad)*radius*spread;
	float f=(e-VICTORY_BAG_SPREAD_T-VICTORY_BAG_HOLD_T)/VICTORY_BAG_RETURN_T;
	if(f<=0.0f){*x=px;*y=py;return 1;}
	if(f>1.0f)f=1.0f;
	float ease=1.0f-(1.0f-f)*(1.0f-f)*(1.0f-f);
	*x=px+(end_x-px)*ease;
	*y=py+(end_y-py)*ease;
	return 1;
}
