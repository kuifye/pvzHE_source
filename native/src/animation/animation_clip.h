#ifndef ANIMATION_CLIP_H
#define ANIMATION_CLIP_H
#include <stddef.h>
#include <stdint.h>

typedef struct { int frame; const char *command, *argument; } AnimEvent;
typedef struct {
    const char *name;
    int frames, loop;
    double fps;
    const AnimEvent *events;
    size_t event_count;
} AnimClip;
typedef struct { const AnimClip *clip; double time; int pending_start; } AnimPlayer;
typedef struct {
    const AnimClip *clip;
    double from, to;
    int include_start, completed;
} AnimStep;
/* Return zero to stop visitation (e.g. after a state change). */
typedef int (*AnimEventVisitor)(const AnimEvent *, uint64_t cycle, void *user);

double anim_clip_duration(const AnimClip *clip);
/* Convert an original zero-based global timeline frame into the clip's
 * zero-based AnimEvent frame. allow_endpoint is reserved for completion
 * markers (for example jumpOver) at the exclusive clip end. */
int anim_event_clip_relative_frame(int source_frame, int clip_first,
                                   int clip_end, int allow_endpoint,
                                   int *relative_frame);
int anim_clip_frame(const AnimClip *clip, double seconds);
void anim_player_play(AnimPlayer *player, const AnimClip *clip, int restart);
AnimStep anim_player_advance(AnimPlayer *player, double seconds);
/* Events use (from,to], plus frame zero on initial entry. Lists must be sorted
 * by frame. Full command/argument are retained; game code chooses handlers.
 * A step snapshots the old clip, so switching players cannot mix event lists. */
uint64_t anim_step_events(const AnimStep *step, const char *command,
                         AnimEventVisitor visit, void *user);
#endif
