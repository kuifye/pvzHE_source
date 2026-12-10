#ifndef AWARD_VIDEO_H
#define AWARD_VIDEO_H

enum { AWARD_VIDEO_PLAYING, AWARD_VIDEO_FINISHED, AWARD_VIDEO_FAILED };
int award_video_open(void);
int award_video_update(float dt);
void award_video_draw(void);
void award_video_close(void);

#endif
