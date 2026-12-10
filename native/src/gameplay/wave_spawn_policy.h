#ifndef WAVE_SPAWN_POLICY_H
#define WAVE_SPAWN_POLICY_H
/* Stack-owned, one synchronous wave. No gameplay/save layout changes. */
typedef struct {
 int halve,enemy_requests,gatling_used,gatling_types[4];
} WaveSpawnPolicy;
static inline int wave_spawn_policy_allow(WaveSpawnPolicy *p,int type,int hypno){
 if(hypno)return 1; /* Scripted allies are not enemy wave pressure. */
 int ordinal=p->enemy_requests++;
 if(p->halve && (ordinal&1))return 0; /* ceil(N/2), across all sources together */
 for(int i=0;i<4;i++)if(type>=0 && type==p->gatling_types[i]){
  if(p->gatling_used)return 0;
  p->gatling_used=1;break;
 }
 return 1;
}
#endif
