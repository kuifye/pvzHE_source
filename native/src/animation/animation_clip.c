#include "animation_clip.h"
#include <math.h>
#include <string.h>
#include <limits.h>

static int valid(const AnimClip *c) {
    return c && c->frames > 0 && isfinite(c->fps) && c->fps > 0.0;
}
double anim_clip_duration(const AnimClip *c) {
    return valid(c) ? c->frames / c->fps : 0.0;
}
int anim_event_clip_relative_frame(int source_frame, int clip_first,
                                   int clip_end, int allow_endpoint,
                                   int *relative_frame) {
    if (!relative_frame || clip_first < 0 || clip_end < clip_first ||
        source_frame < clip_first || source_frame > clip_end ||
        (source_frame == clip_end && !allow_endpoint)) return 0;
    *relative_frame = source_frame - clip_first;
    return 1;
}
int anim_clip_frame(const AnimClip *c, double t) {
    if (!valid(c) || !isfinite(t) || t < 0.0) return 0;
    double duration = anim_clip_duration(c);
    if (c->loop) t = fmod(t, duration);
    else if (t >= duration) return c->frames - 1;
    double f = floor(t * c->fps);
    return f >= c->frames ? c->frames - 1 : (int)f;
}
void anim_player_play(AnimPlayer *p, const AnimClip *c, int restart) {
    if (!p || (!restart && p->clip == c)) return;
    p->clip = c; p->time = 0.0; p->pending_start = 1;
}
AnimStep anim_player_advance(AnimPlayer *p, double dt) {
    AnimStep s = {0};
    if (!p || !valid(p->clip) || !isfinite(dt) || dt < 0.0) return s;
    s.clip = p->clip; s.from = p->time;
    s.to = s.from + dt;
    if (!isfinite(s.to)) return (AnimStep){0};
    double duration = anim_clip_duration(p->clip);
    if (!p->clip->loop && s.to >= duration) s.to = duration;
    s.include_start = p->pending_start;
    s.completed = !p->clip->loop && s.to >= duration;
    p->pending_start = 0; p->time = s.to;
    return s;
}
uint64_t anim_step_events(const AnimStep *s, const char *command,
                         AnimEventVisitor visit, void *user) {
    if (!s || !valid(s->clip) || !isfinite(s->from) || !isfinite(s->to) ||
        s->from < 0.0 || s->to < s->from) return 0;
    const AnimClip *c = s->clip;
    if (!c->events || !c->event_count) return 0;
    double duration = anim_clip_duration(c);
    double first = c->loop ? floor(s->from / duration) : 0.0;
    double last = c->loop ? floor(s->to / duration) : 0.0;
    /* Refuse unrepresentable cycle indices rather than invoking integer UB. */
    if (last >= (double)UINT64_MAX) return 0;
    uint64_t count = 0, end = (uint64_t)last;
    for (uint64_t cycle = (uint64_t)first;; ++cycle) {
        for (size_t i = 0; i < c->event_count; ++i) {
            const AnimEvent *e = &c->events[i];
            if (e->frame < 0 || e->frame >= c->frames) continue;
            if (command && (!e->command || strcmp(command, e->command))) continue;
            double at = cycle * duration + e->frame / c->fps;
            if (at > s->to || !(at > s->from ||
                (s->include_start && s->from == 0.0 && at == 0.0))) continue;
            ++count;
            if (visit && !visit(e, cycle, user)) return count;
        }
        if (cycle == end) break;
    }
    return count;
}
