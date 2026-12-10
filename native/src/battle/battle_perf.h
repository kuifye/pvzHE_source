#ifndef BATTLE_PERF_H
#define BATTLE_PERF_H
int battle_perf_active(void);
int battle_perf_finished(void);
void battle_perf_end(void);
void battle_perf_start(void);
void battle_perf_set_fixture(int fixture);
void battle_perf_update(void);
void battle_perf_draw(void);
void battle_perf_frame(unsigned long long update,unsigned long long prepare,unsigned long long draw,unsigned long long wait,unsigned long long swap);
const char *battle_perf_label(void);
void battle_perf_log(const char *fmt,...);
#endif
