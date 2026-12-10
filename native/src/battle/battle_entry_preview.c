#include <stdint.h>
#include <string.h>
#include "battle_entry_preview.h"
#include "battle_wave_spawn_rules.h"
#include "gameplay/challenge_balance.h"
#include "gameplay/challenge_wave.h"
#include "battle_level_override.h"  /* v212：入场预览与实际波表同源 */
#include "orig/td_zombie.h"

static const char *const ENTRY_PREVIEW_NO_FILL[] = {
    "ZombieBobsledMember", "ZombieBobsledMemberRedHelmet",
    "ZombieBoss", "ZombieBossDave", "ZombieBossEdgarII"
};

static int preview_type(const char *name) {
    return (int)(td_zombie_find(name) - TD_ZOMBIE_DEFS);
}

static void add_preview_type(int type,int *types,int *weights,int *unique,int max,
                             int *night_football_count, int night_wave) {
    const char *name = TD_ZOMBIE_DEFS[type].name;
    if (night_football_count) {
        unsigned behave = TD_ZOMBIE_DEFS[type].behave;
        if (battle_night_early_witch(name, behave & TD_ZBF_BUNGEE, night_wave)) return;
        const char *replacement = battle_night_spawn_replacement(name, behave & TD_ZBF_BUNGEE,
                                           behave & TD_ZBF_DANCER, night_football_count);
        if (replacement) type = (int)(td_zombie_find(replacement) - TD_ZOMBIE_DEFS);
    }
    int k=0;while(k<*unique && types[k]!=type)++k;
    if(k==*unique) {
        if(*unique==max)return;
        types[k]=type;weights[k]=0;++*unique;
    }
    weights[k] += night_football_count ? battle_night_wave_copies(TD_ZOMBIE_DEFS[type].name) : 1;
}

static uint32_t next_random(uint32_t *state) {
    *state=*state*1664525u+1013904223u;return *state;
}
/* challenge_wave_plan uses a callback. Keep preview picks isolated from gameplay RNG. */
static uint32_t preview_wave_rng;
static unsigned int preview_wave_random(void) {
    return next_random(&preview_wave_rng) >> 8;
}

static int may_fill_preview(int type) {
    const char *name=TD_ZOMBIE_DEFS[type].name;
    for(unsigned i=0;i<sizeof(ENTRY_PREVIEW_NO_FILL)/sizeof(ENTRY_PREVIEW_NO_FILL[0]);++i)
        if(!strcmp(name,ENTRY_PREVIEW_NO_FILL[i]))return 0;
    return 1;
}
static int preview_is_bungee(int type) {
    return type>=0 && type<TD_ZOMBIE_DEF_COUNT && (TD_ZOMBIE_DEFS[type].behave & TD_ZBF_BUNGEE)!=0;
}
void battle_entry_preview_sort(BattleEntryPreview *items,int count) {
    if(!items || count<2)return;
    for(int i=1;i<count;++i) {
        BattleEntryPreview item=items[i];int bungee=preview_is_bungee(item.type),j=i;
        while(j>0) {
            int previous_bungee=preview_is_bungee(items[j-1].type);
            if(previous_bungee<bungee || (previous_bungee==bungee && items[j-1].row<=item.row))break;
            items[j]=items[j-1];--j;
        }
        items[j]=item;
    }
}
int battle_entry_roster(const TowerDefenseLevelConfig *level, int *types, int *weights, int max) {
    if (!level || max <= 0) return 0;
    int unique = 0;
    uint32_t rng=2166136261u;
    for(const char *p=level->name;p && *p;++p){rng^=(unsigned char)*p;rng*=16777619u;}
    int football_count = 0;
    int *night_count = battle_is_dave_chapter_six(level) ? &football_count : NULL;
    const TowerDefenseLevelWaveManagerConfig *manager = level_wave_manager(level);
    preview_wave_rng = rng;
    for (int wave = 0; wave < manager->waveCount; ++wave) {
        WaveSpawnPolicy policy = battle_wave_spawn_policy(level, preview_type);
        int source = battle_wave_source_index(wave);
        ChallengeWaveSpawn extra[64];
        int n = challenge_wave_plan(level->name, source, extra, 64, preview_wave_random);
        if (chb_is_challenge(level->name)) n = chb_halve(n);
        for (int i = 0; i < n; ++i) {
            int type = preview_type(extra[i].zombie);
            if (!extra[i].hypno && wave_spawn_policy_allow(&policy, type, 0))
                add_preview_type(type, types, weights, &unique, max, night_count, wave + 1);
        }
        const TowerDefenseLevelWaveConfig *w = &manager->wave[wave];
        int cones = 0;
        for (int j = 0; j < w->spawnCount; ++j) {
            int type = preview_type(w->spawn[j].zombie);
            for (int k = 0; k < w->spawn[j].num; ++k) {
                if (w->spawn[j].line == WAVE_SPAWN_LINE_FROZEN)
                    add_preview_type(type, types, weights, &unique, max, NULL, 0);
                else if (wave_spawn_policy_allow(&policy, type, 0)) {
                    add_preview_type(type, types, weights, &unique, max, night_count, wave + 1);
                    if (night_count && !strcmp(TD_ZOMBIE_DEFS[type].name, "ZombieNormalCone")) ++cones;
                }
            }
        }
        int extra_cones = battle_night_wave_growth(cones, wave + 1, manager->waveCount);
        for (int i = 0; i < extra_cones; ++i)
            add_preview_type(preview_type("ZombieNormalCone"), types, weights, &unique, max, NULL, 0);
        int giants = battle_night_wave_giants(level, wave + 1, manager->waveCount,
                                              (int)manager->flagWaveInterval);
        for (int i = 0; i < giants; ++i)
            add_preview_type(preview_type("ZombieGargantuar"), types, weights, &unique, max, NULL, 0);
        if (battle_night_has_disco_escort(level->name, wave + 1))
            add_preview_type(preview_type("ZombieDiscoFire"), types, weights, &unique, max, NULL, 0);
    }
    return unique;
}

int battle_entry_preview(const TowerDefenseLevelConfig *level,int rows,BattleEntryPreview out[BATTLE_ENTRY_PREVIEW_MAX]) {
    if(!level || !out || rows<1 || rows>6)return 0;
    int max = rows * 4;
    int types[BATTLE_ENTRY_PREVIEW_MAX], weights[BATTLE_ENTRY_PREVIEW_MAX];
    int unique = battle_entry_roster(level, types, weights, max);
    uint32_t rng = 2166136261u;
    for (const char *p = level->name; p && *p; ++p) { rng ^= (unsigned char)*p; rng *= 16777619u; }
    int slots[BATTLE_ENTRY_PREVIEW_MAX];for(int i=0;i<max;++i)slots[i]=i;
    for(int i=max-1;i>0;--i){int j=(int)(next_random(&rng)%(unsigned)(i+1));int t=slots[i];slots[i]=slots[j];slots[j]=t;}
    int count=unique;
    for(int i=0;i<unique;++i)out[i]=(BattleEntryPreview){types[i],slots[i]%rows,slots[i]/rows};
    int total=0;for(int i=0;i<unique;++i)total+=weights[i];
    /* Original makes a fixed number of picks. A preview=false pick is skipped,
     * not retried, so the final lineup can contain fewer than eight zombies. */
    int attempts=8-unique;
    for(int i=0;i<attempts && count<max && total>0;++i) {
        int value=(int)(next_random(&rng)%(unsigned)total),pick=0;
        while(pick+1<unique && value>=weights[pick]){value-=weights[pick];++pick;}
        if(!may_fill_preview(types[pick]))continue;
        out[count]=(BattleEntryPreview){types[pick],slots[count]%rows,slots[count]/rows};++count;
    }
    return count;
}
