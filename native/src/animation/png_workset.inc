/* Bounded workset telemetry and state-dependent eviction hints. Included by
 * png_sprite_cache.c so all observations reuse the existing cache and keys. */
#ifndef PVZ_CACHE_POLICY_DYNAMIC
#define PVZ_CACHE_POLICY_DYNAMIC 1
#endif
#define WS_PAGES 2048
#define WS_BUCKETS 4096
#define WS_CLIPS 256
#define WS_ENTITIES 256
#define WS_HIST 2049
static int ws_dynamic=PVZ_CACHE_POLICY_DYNAMIC,ws_lookahead,ws_warm;
static int ws_group_policy,ws_group_lookahead,ws_group_warm;
static unsigned long long ws_group_cpu_budget;
static unsigned ws_replay_depth;
static unsigned ws_warm_cursor,ws_warm_enqueued,ws_warm_explicit_queued,ws_warm_pressure_skips,ws_warm_unknown_skips,ws_warm_scanned;
static unsigned ws_clock=2,ws_page_count,ws_clip_count,ws_overflow,ws_group_id;
static int ws_heads[WS_BUCKETS],ws_started,ws_clip_heads[512],ws_entity_heads[512];
static char ws_level[96],ws_load[64];static int ws_scene=-1;static unsigned ws_seed;
static void (*ws_log)(const char*,...);
typedef struct {char key[160];unsigned hash;int next;unsigned current,soon,cycle;
 unsigned loads,metadata_retry,miss_stamp,png_decodes,ram_restores;unsigned long long bytes,total_us,repeat_us,last_us;unsigned retain_until;int absent;} WsPage;
typedef struct {char owner[64],path[160];int action,frames,loop,gray,replay,single;float fps;
 unsigned stamp,hash;int hash_next;unsigned short page_ids[128],page_ref_count;unsigned long long current_mask,next_mask,current_more[15],next_more[15];int mask_overflow;} WsClip;
typedef struct {char owner[64];int action;unsigned count,stamp,hash;int hash_next;} WsEntity;
static WsPage ws_pages[WS_PAGES];static WsClip ws_clips[WS_CLIPS];static WsEntity ws_entities[WS_ENTITIES];
static unsigned ws_entity_count,ws_pending_pages,ws_missing_frames,ws_missing_stamp;static unsigned long long ws_hist[WS_HIST],ws_intervals,ws_interval_max;
static PngSpriteCacheStats ws_base;
static void(*ws_phase_reset)(void);static void(*ws_phase_report)(void(*)(const char*,...),unsigned);
static unsigned long long ws_clean_hist[WS_HIST],ws_clean_samples,ws_clean_max;
void png_sprite_cache_workset_profiling(void(*reset)(void),void(*report)(void(*)(const char*,...),unsigned)){ws_phase_reset=reset;ws_phase_report=report;}
static SpriteDrawStats ws_draw_base;static unsigned ws_failure_base;
static void (*ws_read_draws)(SpriteDrawStats*);static unsigned (*ws_read_failures)(void);
void png_sprite_cache_workset_correctness(void (*read)(SpriteDrawStats*),unsigned (*failures)(void)){ws_read_draws=read;ws_read_failures=failures;}
static unsigned ws_owner_hash;
static char ws_owner[64];static int ws_action,ws_loop;static float ws_fps;
static unsigned long long ws_last_report,ws_probe_us,ws_probe_max_us,ws_previous_report_us;static unsigned ws_probes;
static int ws_live(unsigned stamp){return stamp && (unsigned)(ws_clock-stamp)<=1u;}
static void ws_init_tables(void){for(int i=0;i<WS_BUCKETS;i++)ws_heads[i]=-1;for(int i=0;i<512;i++)ws_clip_heads[i]=ws_entity_heads[i]=-1;ws_started=1;}
static WsPage *ws_find(const char *key,int create){
 if(!ws_started)ws_init_tables();
 unsigned h=key_hash(key),b=h%WS_BUCKETS;
 for(int i=ws_heads[b];i>=0;i=ws_pages[i].next)if(ws_pages[i].hash==h&&!strcmp(ws_pages[i].key,key))return &ws_pages[i];
 if(!create)return NULL;
 if(ws_page_count==WS_PAGES || strlen(key)>=160){++ws_overflow;return NULL;}
 WsPage *p=&ws_pages[ws_page_count];memset(p,0,sizeof(*p));strcpy(p->key,key);p->hash=h;p->next=ws_heads[b];ws_heads[b]=(int)ws_page_count++;
 /* Observe residency without touching LRU, hits or request counters. */
 for(int i=g_hash_heads[h%PNG_HASH_BUCKETS];i>=0;i=g_cache[i].hash_next)
  if(g_cache[i].hash==h&&!strcmp(g_cache[i].key,key)){p->bytes=g_cache[i].bytes;p->absent=!g_cache[i].tex;break;}
 if(negative_find(key,h)>=0)p->absent=1;
 return p;
}
static void ws_current(WsPage *p){
 if(!p)return;
 p->current=ws_clock;if(ws_warm)p->retain_until=ws_clock+2u;if(!PVZ_PERF_STATS||p->absent||p->miss_stamp==ws_clock)return;
 int resident=0;for(int i=g_hash_heads[p->hash%PNG_HASH_BUCKETS];i>=0;i=g_cache[i].hash_next)
  if(g_cache[i].hash==p->hash&&!strcmp(g_cache[i].key,p->key)){resident=g_cache[i].tex!=NULL;break;}
 if(!resident){p->miss_stamp=ws_clock;++ws_pending_pages;if(ws_missing_stamp!=ws_clock){ws_missing_stamp=ws_clock;++ws_missing_frames;}}
}
/* v329: HUD/feedback pages are read as UI state, not as background art.
 * Card faces and HUD chrome already live in the resident asset layer; the
 * pages that still come through this cache are the wave banners, full-screen
 * callouts and pause overlay. While zombies churn, these must not be the
 * first victims -- a missing banner reads as a UI flicker. Tier 4 is only a
 * soft rank: oldest_entry() still evicts it when no lower tier is left, so
 * protected_stalls cannot spike. The LRU A/B baseline (dynamic=0) is intact. */
static int ws_ui_feedback(const char *key){
 static const char *const prefixes[]={
  "effects/battle_word/",
  "effects/doom_explosion/",
  "effects/pause/",
  "effects/notes/"
 };
 for(unsigned i=0;i<sizeof(prefixes)/sizeof(prefixes[0]);++i){
  size_t n=strlen(prefixes[i]);
  if(!strncmp(key,prefixes[i],n))return 1;
 }
 return 0;
}
static int ws_priority_for(const char *key,int dynamic,int warm){
 /* v367：UI 壳的 RAM 副本（ui_shell_cache）不是投机缓存，是启动阶段的
  * 预载目标 —— 被挤掉就等于把卡顿还给玩家。放在 dynamic 短路之前，
  * 两种策略下都保持最高保留级。 */
 if(!strncmp(key,"ui:",3))return 4;
 if(!dynamic)return 0;
 if(ws_ui_feedback(key))return 4;
 WsPage *p=ws_find(key,0);if(!p)return 0;
 if(ws_live(p->current))return 3;
 if(ws_live(p->soon))return 2;
 /* Soft retention, never an un-evictable pin: under pressure LRU still wins. */
 if(warm&&p->retain_until&&(int32_t)(p->retain_until-ws_clock)>=0)return 2;
 if(ws_live(p->cycle))return 1;
 return 0;
}
static int ws_priority(const char *key){return ws_priority_for(key,ws_dynamic,ws_warm);}
void png_sprite_cache_set_policy(int dynamic){ws_dynamic=!!dynamic;}
int png_sprite_cache_policy(void){return ws_dynamic;}
void png_sprite_cache_set_lookahead(int enabled){ws_lookahead=!!enabled;}
int png_sprite_cache_lookahead(void){return ws_lookahead;}
void png_sprite_cache_set_warm(int enabled){ws_warm=!!enabled;}
int png_sprite_cache_warm(void){return ws_warm;}
void png_sprite_cache_workset_logger(void (*log)(const char*,...)){ws_log=log;}
void png_sprite_cache_workset_context(const char *owner,int action,int loop,float fps){
 if(!PVZ_PERF_STATS&&!ws_dynamic)return;
 if(!owner)owner="";if(strcmp(ws_owner,owner)){snprintf(ws_owner,sizeof(ws_owner),"%s",owner);ws_owner_hash=key_hash(ws_owner);}ws_action=action;ws_loop=loop;ws_fps=fps;
}
void png_sprite_cache_workset_replay(int begin){if(begin)++ws_replay_depth;else if(ws_replay_depth)--ws_replay_depth;}
void png_sprite_cache_workset_timing(int loop,float fps){ws_loop=loop;ws_fps=fps;}
static void ws_note_layer_impl(const char *path,int frames,int frame,int gray,int single){
 if((!PVZ_PERF_STATS&&!ws_dynamic)||!ws_owner[0]||!path||frames<1||frames>4096)return;
 int loop=ws_replay_depth?0:ws_loop;
 if(!ws_started)ws_init_tables();
 unsigned hash=key_hash(path)^(ws_owner_hash*16777619u)^(unsigned)ws_action*83492791u^(unsigned)gray*73856093u^(unsigned)single*19349663u^(unsigned)!!ws_replay_depth;
 unsigned bucket=hash&511u,k=ws_clip_count;
 for(int i=ws_clip_heads[bucket];i>=0;i=ws_clips[i].hash_next)
  if(ws_clips[i].hash==hash&&ws_clips[i].single==single&&ws_clips[i].replay==!!ws_replay_depth&&ws_clips[i].action==ws_action&&ws_clips[i].gray==gray&&!strcmp(ws_clips[i].owner,ws_owner)&&!strcmp(ws_clips[i].path,path)){k=(unsigned)i;break;}
 if(k==ws_clip_count){if(k==WS_CLIPS){++ws_overflow;return;}++ws_clip_count;memset(&ws_clips[k],0,sizeof(ws_clips[k]));snprintf(ws_clips[k].owner,64,"%s",ws_owner);snprintf(ws_clips[k].path,160,"%s",path);ws_clips[k].hash=hash;ws_clips[k].hash_next=ws_clip_heads[bucket];ws_clip_heads[bucket]=(int)k;}
 WsClip *c=&ws_clips[k];int first=c->stamp!=ws_clock;
 int same_semantics=!first&&c->frames==frames&&c->loop==loop&&c->fps==ws_fps;
 if(first){c->current_mask=c->next_mask=0;c->mask_overflow=0;memset(c->current_more,0,sizeof(c->current_more));memset(c->next_more,0,sizeof(c->next_more));}
 c->stamp=ws_clock;c->action=ws_action;c->gray=gray;c->loop=loop;c->replay=!!ws_replay_depth;c->fps=ws_fps;c->frames=frames;c->single=single;
 if(single&&same_semantics)return;
 if(single){char key[160];page_key(key,sizeof(key),path,gray);WsPage*p=ws_find(key,1);if(p){ws_current(p);if(loop)p->cycle=ws_clock;}c->current_mask=c->next_mask=1;return;}
 if(frame<0)frame=0;
 if(frame>=frames)frame=frames-1;
 int current=frame/4,pages=(frames+3)/4,next=current+1;
 if(next>=pages)next=loop?0:current;
 if(ws_replay_depth)next=current;
 /* The workset is a union of pages, not a per-entity draw list. Once this
  * exact clip/page pair was recorded in this epoch, repeating path formatting,
  * page hashing and residency queries cannot change the union or priorities.
  * Census remains separate; a new epoch always refreshes the live stamps. */
 if(same_semantics){
  unsigned long long seen_current=current<64?c->current_mask:c->current_more[current/64-1];
  unsigned long long seen_next=next<64?c->next_mask:c->next_more[next/64-1];
  if((seen_current&(1ULL<<(current%64)))&&(seen_next&(1ULL<<(next%64))))return;
 }
 if(current<64)c->current_mask|=1ULL<<current;else {c->mask_overflow=1;c->current_more[current/64-1]|=1ULL<<(current%64);}
 if(next<64)c->next_mask|=1ULL<<next;else {c->mask_overflow=1;c->next_more[next/64-1]|=1ULL<<(next%64);}
 const char *dot=strrchr(path,'.');if(!dot)return;
 int from=(first&&loop)?0:current,to=(first&&loop)?pages:current+1;
 if(pages<=128){
  if(c->page_ref_count!=pages){
   for(int page=0;page<pages;page++){
    char part[160],key[160];int n=snprintf(part,sizeof(part),"%.*s__part%03d.png",(int)(dot-path),path,page);
    WsPage *p=NULL;if(n>0&&n<160){page_key(key,sizeof(key),part,gray);p=ws_find(key,1);}else ++ws_overflow;
    c->page_ids[page]=p?(unsigned short)(p-ws_pages):65535u;
   }c->page_ref_count=(unsigned short)pages;
  }
  for(int page=from;page<to;page++){unsigned id=c->page_ids[page];if(id==65535u)continue;WsPage *p=&ws_pages[id];if(loop)p->cycle=ws_clock;if(page==current)ws_current(p);}
  unsigned id=c->page_ids[next];if(id!=65535u){WsPage*p=&ws_pages[id];p->soon=ws_clock;if(ws_warm)p->retain_until=ws_clock+3u;}
 }else{
  for(int page=from;page<to;page++){
   char part[160],key[160];int n=snprintf(part,sizeof(part),"%.*s__part%03d.png",(int)(dot-path),path,page);if(n<=0||n>=160){++ws_overflow;continue;}
   page_key(key,sizeof(key),part,gray);WsPage*p=ws_find(key,1);if(!p)continue;if(loop)p->cycle=ws_clock;if(page==current)ws_current(p);
  }
  char part[160],key[160];int n=snprintf(part,sizeof(part),"%.*s__part%03d.png",(int)(dot-path),path,next);
  if(n>0&&n<160){page_key(key,sizeof(key),part,gray);WsPage*p=ws_find(key,1);if(p){p->soon=ws_clock;if(ws_warm)p->retain_until=ws_clock+3u;}}
 }
 if(ws_lookahead&&!(ws_warm&&ws_dynamic)&&next!=current)png_sprite_cache_prefetch_page(path,frames,next*4,gray);
}
static void ws_note_layer(const char*p,int n,int f,int g,int single){unsigned long long t=sprite_profile_begin(SDS_PHASE_WORKSET);ws_note_layer_impl(p,n,f,g,single);sprite_profile_end(SDS_PHASE_WORKSET,t);}
void png_sprite_cache_workset_layer(const char *p,int n,int f,int g){ws_note_layer(p,n,f,g,0);}
void png_sprite_cache_workset_texture(const char *p,int n,int f,int g){ws_note_layer(p,n,f,g,1);}
void png_sprite_cache_workset_entity(const char *owner,int action){
 if(!PVZ_PERF_STATS||!owner)return;
 if(!ws_started)ws_init_tables();
 unsigned hash=key_hash(owner)^((unsigned)action*83492791u),bucket=hash&511u,k=ws_entity_count;
 for(int i=ws_entity_heads[bucket];i>=0;i=ws_entities[i].hash_next)if(ws_entities[i].hash==hash&&ws_entities[i].action==action&&!strcmp(ws_entities[i].owner,owner)){k=(unsigned)i;break;}
 if(k==ws_entity_count){if(k==WS_ENTITIES){++ws_overflow;return;}++ws_entity_count;memset(&ws_entities[k],0,sizeof(ws_entities[k]));snprintf(ws_entities[k].owner,64,"%s",owner);ws_entities[k].action=action;ws_entities[k].hash=hash;ws_entities[k].hash_next=ws_entity_heads[bucket];ws_entity_heads[bucket]=(int)k;}
 WsEntity *e=&ws_entities[k];if(e->stamp!=ws_clock)e->count=0;e->stamp=ws_clock;++e->count;
}
/* T17：已解码页的历史成本只用于预测下一个同步加载是否越过
 * 剩余预算。未观测页返回 0，允许正常首次加载避免饥饿。 */
static unsigned long long ws_predict_request_us(const char *key) {
 if(!PVZ_PERF_STATS)return 0;
 WsPage *p=ws_find(key,0);
 if(!p || !p->loads)return 0;
 unsigned long long avg=p->total_us/p->loads;
 return p->last_us>avg?p->last_us:avg;
}
static WsPage *ws_loaded(const char *key,unsigned long long bytes,unsigned long long us){
 if(!PVZ_PERF_STATS&&!ws_dynamic)return NULL;
 WsPage*p=ws_find(key,1);if(!p)return NULL;p->bytes=bytes;p->absent=0;
 if(PVZ_PERF_STATS){if(p->loads)p->repeat_us+=us;++p->loads;p->total_us+=us;p->last_us=us;}
 return p;
}
/* Only prepare may probe headers: no filesystem or GPU operations in draw. */
/* Metadata probing is observational and strictly bounded. The old loop
 * could walk all 2048 workset records each frame just to find two candidates,
 * competing with animation/draw work on Vita in dense survival waves. */
static void ws_metadata_prepare(unsigned long long started){
 (void)started;
 if(!PVZ_PERF_STATS && !(ws_warm&&ws_dynamic&&ws_lookahead))return;
 if(!ws_page_count)return;
 unsigned long long began=sceKernelGetProcessTimeWide();unsigned probes=0;
 static unsigned cursor;
 const unsigned scan_window=ws_page_count<64u?ws_page_count:64u;
 for(unsigned n=0;n<scan_window && probes<2;n++){
  WsPage*p=&ws_pages[cursor++%ws_page_count];
  if(p->bytes || p->absent || !(ws_live(p->cycle)||ws_live(p->current)||ws_live(p->soon)))continue;
  char plain[160],relative[192];const char*key=key_variant(p->key,plain,sizeof(plain))?plain:p->key;
  snprintf(relative,sizeof(relative),"assets/game/%.159s",key);unsigned long long bytes=0;++probes;
  /* Unknown/loose sizes stay unknown until a real load supplies them. */
  if(sprite_pack_probe_cached(relative,&bytes)>0)p->bytes=bytes;
 }
 unsigned long long elapsed=sceKernelGetProcessTimeWide()-began;ws_probe_us+=elapsed;ws_probes+=probes;if(elapsed>ws_probe_max_us)ws_probe_max_us=elapsed;
}
/* T22: promote observed next/loop pages into the normal prepare queue.
 * Never force evictions for speculative work: keep >=8 MiB of headroom,
 * require a known physical-size estimate and cap additions at two/frame.
 * The existing prepare() budget still determines when decoding happens.
 * Warming is opt-in (dynamic,prefetch,warm), not a gameplay load barrier. */
static void ws_warm_prepare(void) {
 if(!ws_warm||!ws_dynamic||!ws_lookahead||!ws_page_count||g_prefetch_issued>=2)return;
 const unsigned long long guard=8ULL*1024ULL*1024ULL;
 unsigned accepted=0;
 /* Bounded metadata scan: 64 pages/pass; rotate even when no candidate
  * was accepted, otherwise one cold prefix can starve later clip pages. */
 const unsigned scan_window=ws_page_count<64u?ws_page_count:64u;
 const unsigned cursor=ws_warm_cursor;
 for(int pass=0;pass<2&&accepted<2&&g_prefetch_issued<2;pass++) {
  for(unsigned n=0;n<scan_window&&accepted<2&&g_prefetch_issued<2;n++) {
   unsigned at=(cursor+n)%ws_page_count;
   ++ws_warm_scanned;
   WsPage*p=&ws_pages[at];
   if(p->absent||ws_live(p->current))continue;
   int eligible=pass==0 ? ws_live(p->soon) : (ws_live(p->cycle)&&!ws_live(p->soon));
   if(!eligible)continue;
   if(!p->bytes){++ws_warm_unknown_skips;continue;}
   if(!png_warm_can_admit(g_metrics.resident_bytes,
      texture_retire_pending_bytes(),p->bytes,g_budget_bytes,guard))
      {++ws_warm_pressure_skips;continue;}
   int known=0;
   for(int ci=g_hash_heads[p->hash%PNG_HASH_BUCKETS];ci>=0;ci=g_cache[ci].hash_next)
    if(g_cache[ci].valid&&g_cache[ci].hash==p->hash&&!strcmp(g_cache[ci].key,p->key))
     {known=1;break;}
   if(known)continue;
   int pending=0;
   for(unsigned j=0;j<g_request_count;j++)
    if(g_requests[j].hash==p->hash&&!strcmp(g_requests[j].key,p->key))
     {pending=1;break;}
   if(pending||g_request_count>=PNG_REQUEST_LIMIT)continue;
   unsigned before=g_request_count;
   g_prefetching=1;request(p->key,4,0);g_prefetching=0;
   if(g_request_count>before){
    g_requests[g_request_count-1].prefetch=1;
    ++accepted;++g_prefetch_issued;++ws_warm_enqueued;
   }
  }
 }
 ws_warm_cursor=(cursor+scan_window)%ws_page_count;
}

void png_sprite_cache_workset_interval(unsigned long long us){png_sprite_cache_workset_interval_profiled(us,0);}
void png_sprite_cache_workset_interval_profiled(unsigned long long us,int sampled){
 if(!PVZ_PERF_STATS||ws_scene<0)return;
 unsigned bin=(unsigned)(us/1000);if(bin>=WS_HIST)bin=WS_HIST-1;++ws_hist[bin];++ws_intervals;if(us>ws_interval_max)ws_interval_max=us;
 if(!sampled){++ws_clean_hist[bin];++ws_clean_samples;if(us>ws_clean_max)ws_clean_max=us;}
}
static unsigned long long ws_percentile_from(const unsigned long long *hist,unsigned long long count,unsigned long long max,unsigned pct){
 unsigned long long target=(count*pct+99)/100,sum=0;if(!target)return 0;
 for(unsigned i=0;i<WS_HIST;i++){sum+=hist[i];if(sum>=target)return i==WS_HIST-1?max:(unsigned long long)(i+1)*1000;}return max;
}
static unsigned long long ws_percentile(unsigned pct){return ws_percentile_from(ws_hist,ws_intervals,ws_interval_max,pct);}
void png_sprite_cache_workset_timing_snapshot(unsigned long long *samples,unsigned long long *p95,unsigned long long *p99,unsigned long long *maximum,unsigned *missing){
 if(samples)*samples=ws_intervals;if(p95)*p95=ws_percentile(95);if(p99)*p99=ws_percentile(99);if(maximum)*maximum=ws_interval_max;if(missing)*missing=ws_missing_frames;
}

void png_sprite_cache_workset_report(int force){
 if(!PVZ_PERF_STATS||!ws_log||ws_scene<0)return;
 unsigned long long now=sceKernelGetProcessTimeWide();if(!force&&now-ws_last_report<10000000ULL)return;ws_last_report=now;
 unsigned long long theory=0,near=0,repeated_us=0;unsigned unknown=0,active=0,repeats=0;
 for(unsigned i=0;i<ws_page_count;i++){if(ws_pages[i].loads>1)repeats+=ws_pages[i].loads-1;repeated_us+=ws_pages[i].repeat_us;}
 for(unsigned i=0;i<ws_page_count;i++){WsPage*p=&ws_pages[i];int n=p->current==ws_clock||p->soon==ws_clock,live=n||p->cycle==ws_clock;if(!live||p->absent)continue;++active;if(!p->bytes)++unknown;else{theory+=p->bytes;if(n)near+=p->bytes;}}
 ws_log("WORKSET group=%u scene=%d level=%s load=%s seed=%u policy=%s scope=observed_layers budget_bytes=%llu resident_bytes=%llu theoretical_known_bytes=%llu current_next_known_bytes=%llu active_pages=%u unknown_pages=%u overflow=%u samples=%llu p95_upper_us=%llu p99_upper_us=%llu interval_max_us=%llu loads=%u evictions=%u misses=%u failures=%u\n",ws_group_id,ws_scene,ws_level,ws_load,ws_seed,ws_group_policy?"dynamic":"lru",(unsigned long long)g_budget_bytes,g_metrics.resident_bytes,theory,near,active,unknown,ws_overflow,ws_intervals,ws_percentile(95),ws_percentile(99),ws_interval_max,g_metrics.loads-ws_base.loads,g_metrics.evictions-ws_base.evictions,g_metrics.misses-ws_base.misses,g_metrics.failures-ws_base.failures);
 if(ws_read_draws){SpriteDrawStats d;ws_read_draws(&d);unsigned fail=ws_read_failures?ws_read_failures():0;
  ws_log("WS_CORRECTNESS group=%u plant_draws=%llu zombie_draws=%llu plant_holds=%llu zombie_holds=%llu cold_fallbacks=%llu visual_failures=%u\n",ws_group_id,d.plant_draws-ws_draw_base.plant_draws,d.zombie_draws-ws_draw_base.zombie_draws,d.plant_holds-ws_draw_base.plant_holds,d.zombie_holds-ws_draw_base.zombie_holds,d.empty_fallbacks-ws_draw_base.empty_fallbacks,fail>=ws_failure_base?fail-ws_failure_base:fail);}
 ws_log("WS_UNPROFILED group=%u samples=%llu p95_upper_us=%llu p99_upper_us=%llu interval_max_us=%llu profiled_intervals=%llu\n",ws_group_id,ws_clean_samples,ws_percentile_from(ws_clean_hist,ws_clean_samples,ws_clean_max,95),ws_percentile_from(ws_clean_hist,ws_clean_samples,ws_clean_max,99),ws_clean_max,ws_intervals-ws_clean_samples);
 ws_log("WS_TOTAL group=%u repeats=%u repeat_load_us=%llu pending_current_page_frames=%u missing_frames=%u known_demand_exceeds_budget=%d\n",ws_group_id,repeats,repeated_us,ws_pending_pages,ws_missing_frames,theory>g_budget_bytes);
 ws_log("WS_DIAGNOSTIC group=%u lookahead=%d metadata_probes=%u metadata_us=%llu metadata_max_us=%llu previous_report_us=%llu top20_complete=%d quantile_bin_us=1000 metadata_io=0\n",ws_group_id,ws_group_lookahead,ws_probes,ws_probe_us,ws_probe_max_us,ws_previous_report_us,!ws_overflow);
 ws_log("WS_DECODE_BUDGET group=%u predicted_prepare_stops=%u hard_interrupt=0 load_max_us=%llu pressure_wait_max_us=%llu\n",ws_group_id,g_metrics.predicted_prepare_stops-ws_base.predicted_prepare_stops,g_metrics.load_max_us,g_metrics.pressure_wait_max_us);
 ws_log("WS_WARM group=%u enabled=%d dynamic=%d lookahead=%d queued=%u explicit_queued=%u pressure_skips=%u unknown_skips=%u inspected=%u guard_bytes=%u\n",ws_group_id,ws_group_warm,ws_group_policy,ws_group_lookahead,ws_warm_enqueued,ws_warm_explicit_queued,ws_warm_pressure_skips,ws_warm_unknown_skips,ws_warm_scanned,8u*1024u*1024u);
 ws_log("WS_ATOMIC group=%u pose_waits=%u overlay_waits=%u pose_replays=%u short_reloads=%u evicted_recent_draws=%u\n",
  ws_group_id,g_metrics.atomic_pose_waits-ws_base.atomic_pose_waits,
  g_metrics.atomic_overlay_waits-ws_base.atomic_overlay_waits,
  g_metrics.atomic_pose_replays-ws_base.atomic_pose_replays,
  g_metrics.short_reloads-ws_base.short_reloads,
  g_metrics.evicted_recent_draws-ws_base.evicted_recent_draws);
 for(unsigned i=0;i<ws_entity_count;i++){WsEntity*e=&ws_entities[i];if(e->stamp==ws_clock)ws_log("WS_ENTITY group=%u type=%s action=%d count=%u\n",ws_group_id,e->owner,e->action,e->count);}
 for(unsigned i=0;i<ws_clip_count;i++){WsClip*c=&ws_clips[i];if(c->stamp!=ws_clock)continue;ws_log("WS_CLIP group=%u type=%s action=%d clip=%s frames=%d loop=%d fps=%.2f gray=%d current_pages_mask=%llx next_pages_mask=%llx mask_overflow=%d replay=%d full_texture=%d\n",ws_group_id,c->owner,c->action,c->path,c->frames,c->loop,c->fps,c->gray,c->current_mask,c->next_mask,c->mask_overflow,c->replay,c->single);if(c->mask_overflow)for(int b=0;b<15;b++)if(c->current_more[b]||c->next_more[b])ws_log("WS_CLIP_PAGES group=%u type=%s action=%d clip=%s gray=%d block=%d current_pages_mask=%llx next_pages_mask=%llx\n",ws_group_id,c->owner,c->action,c->path,c->gray,b+1,c->current_more[b],c->next_more[b]);}
 unsigned absent_reported=0,absent_total=0;
 for(unsigned i=0;i<ws_page_count;i++)if(ws_pages[i].absent){++absent_total;if(absent_reported<20){ws_log("WS_ABSENT group=%u rank=%u path=%s optional_fallback_possible=1\n",ws_group_id,++absent_reported,ws_pages[i].key);}}
 ws_log("WS_ABSENT_TOTAL group=%u count=%u reported=%u\n",ws_group_id,absent_total,absent_reported);
 int top[20];for(int n=0;n<20;n++)top[n]=-1;
 for(unsigned i=0;i<ws_page_count;i++){WsPage*p=&ws_pages[i];if(p->loads<2)continue;for(int n=0;n<20;n++)if(top[n]<0||p->loads>ws_pages[top[n]].loads){for(int j=19;j>n;j--)top[j]=top[j-1];top[n]=(int)i;break;}}
 for(int n=0;n<20&&top[n]>=0;n++){WsPage*p=&ws_pages[top[n]];char clip[160];snprintf(clip,sizeof(clip),"%s",p->key);char*part=strstr(clip,"__part");if(part)*part=0;
 ws_log("WS_RELOAD group=%u rank=%d path=%s clip=%s bytes=%llu repeats=%u repeat_us=%llu total_load_us=%llu priority=%d png_decodes=%u ram_restores=%u\n",ws_group_id,n+1,p->key,clip,p->bytes,p->loads-1,p->repeat_us,p->total_us,ws_priority_for(p->key,ws_group_policy,ws_group_warm),p->png_decodes,p->ram_restores);}
 DecodedPageStats cpu;decoded_page_cache_stats(&cpu);
 ws_log("WS_CPU_CACHE group=%u budget_bytes=%llu resident_bytes=%llu peak_bytes=%llu hits=%u stores=%u evictions=%u allocation_failures=%u restore_us=%llu restore_max_us=%llu store_us=%llu gpu_budget_unchanged=1\n",ws_group_id,ws_group_cpu_budget,cpu.bytes,cpu.peak_bytes,cpu.hits,cpu.stores,cpu.evictions,cpu.allocation_failures,cpu.restore_us,cpu.restore_max_us,cpu.store_us);
 ws_log("WS_GPU_POOLS group=%u cdram_bytes=%llu other_gpu_bytes=%llu estimated_allocations=%u resident_bytes=%llu png_decodes=%u texture_loads=%u\n",ws_group_id,g_metrics.cdram_bytes,g_metrics.other_gpu_bytes,g_metrics.allocation_estimates,g_metrics.resident_bytes,g_metrics.decode_attempts,g_metrics.loads);
 ws_log("WS_LOAD_PHASES group=%u load_us=%llu load_max_us=%llu packed_read_us=%llu packed_read_max_us=%llu texture_create_us=%llu texture_create_max_us=%llu create_scope=cpu_alloc_map_init async_gpu_time=0\n",ws_group_id,g_metrics.load_us,g_metrics.load_max_us,g_metrics.read_us,g_metrics.read_max_us,g_metrics.texture_create_us,g_metrics.texture_create_max_us);
#ifdef PVZ_VITA_BUILD
 PaletteMemoryStats palette;texture_palette_stats(&palette);
 ws_log("WS_PALETTE group=%u migrations=%u failures=%u reserve_skips=%u direct_requests=%u cdram_reclaimed_total_bytes=%llu savings_scope=cumulative_not_current\n",ws_group_id,palette.migrations,palette.failures,palette.reserve_skips,palette.direct_requests,palette.cdram_reclaimed_total);
#endif
 ws_log("WS_PAGE_FORMAT group=%u hits=%u misses=%u unchanged_keys=1\n",ws_group_id,g_metrics.page_key_hits,g_metrics.page_key_misses);
 if(ws_phase_report)ws_phase_report(ws_log,ws_group_id);
 ws_previous_report_us=sceKernelGetProcessTimeWide()-now;
}
void png_sprite_cache_workset_group(int scene,const char *level,const char *load,unsigned seed){
 if(!PVZ_PERF_STATS&&!ws_dynamic)return;
 if(!level)level="-";
 if(!load)load="interactive";
 if(scene==ws_scene&&!strcmp(ws_level,level)&&!strcmp(ws_load,load)&&ws_seed==seed&&ws_group_policy==ws_dynamic&&ws_group_lookahead==ws_lookahead&&ws_group_warm==ws_warm)return;
 png_sprite_cache_workset_report(1);if(ws_phase_reset)ws_phase_reset();memset(ws_clean_hist,0,sizeof(ws_clean_hist));ws_clean_samples=ws_clean_max=0;ws_scene=scene;snprintf(ws_level,96,"%s",level);snprintf(ws_load,64,"%s",load);ws_seed=seed;ws_group_policy=ws_dynamic;ws_group_lookahead=ws_lookahead;ws_group_warm=ws_warm;ws_group_cpu_budget=decoded_page_cache_get_budget();++ws_group_id;
 ws_page_count=ws_clip_count=ws_entity_count=ws_overflow=0;memset(ws_hist,0,sizeof(ws_hist));ws_intervals=ws_interval_max=0;ws_owner[0]=0;ws_init_tables();ws_base=g_metrics;if(ws_read_draws)ws_read_draws(&ws_draw_base);ws_failure_base=ws_read_failures?ws_read_failures():0;ws_last_report=0;ws_pending_pages=ws_missing_frames=ws_missing_stamp=0;ws_probes=0;ws_probe_us=ws_probe_max_us=ws_previous_report_us=0;ws_warm_cursor=ws_warm_enqueued=ws_warm_explicit_queued=ws_warm_pressure_skips=ws_warm_unknown_skips=ws_warm_scanned=0;
}

static void ws_cache_reset(void){
 png_sprite_cache_workset_report(1);if(ws_phase_reset)ws_phase_reset();memset(ws_clean_hist,0,sizeof(ws_clean_hist));ws_clean_samples=ws_clean_max=0;ws_scene=-1;ws_page_count=ws_clip_count=ws_entity_count=ws_overflow=0;
 memset(ws_hist,0,sizeof(ws_hist));ws_intervals=ws_interval_max=0;ws_owner[0]=0;ws_replay_depth=0;ws_init_tables();memset(&ws_base,0,sizeof(ws_base));
}
