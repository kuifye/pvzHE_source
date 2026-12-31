#ifndef INPUT_PROBE_BINDINGS_H
#define INPUT_PROBE_BINDINGS_H
#include "battle_input.h"
/* Synthetic host bindings; production receives the native SCE_CTRL masks. */
enum {
 SCE_CTRL_START=1u<<0,SCE_CTRL_SQUARE=1u<<1,SCE_CTRL_UP=1u<<2,SCE_CTRL_DOWN=1u<<3,
 SCE_CTRL_LEFT=1u<<4,SCE_CTRL_RIGHT=1u<<5,SCE_CTRL_LTRIGGER=1u<<6,SCE_CTRL_L2=1u<<7,
 SCE_CTRL_RTRIGGER=1u<<8,SCE_CTRL_R2=1u<<9,SCE_CTRL_CROSS=1u<<10,SCE_CTRL_CIRCLE=1u<<11
};
#endif
