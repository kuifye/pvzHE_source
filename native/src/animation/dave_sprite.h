#ifndef DAVE_SPRITE_H
#define DAVE_SPRITE_H
#include <vita2d.h>
#include "dave_clips.h"
/* Call when entering a conversation, before its first draw. */
void dave_sprite_prepare(void);
#define DAVE_SHOP_BUBBLE_FILE "npc/dave/DaveTalkBubbleMirror.png"
int dave_shop_sprite_prepare(int speculative);
void dave_shop_sprite_request_idle(void);
void dave_shop_sprite_release(void);
void dave_sprite_release(void);
vita2d_texture *dave_shop_sprite_page(const DaveClip *clip,int frame,int *local,int *count);
/* Requested pose -> previous resident pose -> matching Idle first-frame asset. */
vita2d_texture *dave_sprite_page(const DaveClip *clip,int frame,int *local,int *count);
#endif
