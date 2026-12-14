#ifndef SLUS_JTBL_80052144_H
#define SLUS_JTBL_80052144_H

/* Present C interface; historical filename and TU boundary remain inferred. */
#include "shared/runtime_dispatch.h"
#include "common.h"
#include "shared/game_work.h"

struct CdCueEffectNode;
struct ObjectNodeHeader;

typedef struct Shared83160 {
    u8 pad00[0x10];
    s32 flags10;
} Shared83160;

extern Shared83160 D_80083160;

extern s32 D_800814A0;

extern void mark_staged_motion_effect_complete(struct CdCueEffectNode *);
extern void mark_sine_motion_effect_complete(struct ObjectNodeHeader *node);
extern void mark_timed_animation_sequence_complete(struct ObjectNodeHeader *node);
extern void mark_fade_in_out_effect_complete(struct CdCueEffectNode *);
extern void mark_color_fade_effect_complete(struct CdCueEffectNode *);

/* Advances the timed child sequence and retires the controller when all children finish. */


#endif
