#ifndef SHARED_FADE_EFFECT_H
#define SHARED_FADE_EFFECT_H

#include "common.h"
#include "shared/sprite_frame_state.h"

/* Body shared by damped fade callbacks and their effect creators. */
typedef struct DampedFadeBody {
    SpriteColor base_color; /* packed at creation, read as RGB by fade callbacks */
    /* UNION: advance_damped_effect_and_expire and advance_damped_motion_and_fade_effect each write the red,
     * green and blue bytes of current on their DampedFadeBody and then copy the same word to output. */
    union { struct { u8 red, green, blue, pad; } color; s32 packed; } current;
    s32 output;
    u8 pad0c[0x8];
    u16 angle; /* set by spawn_randomized_directional_effect; no reader identified */
    u8 pad16[0x1c];
    s16 remaining, total;
} DampedFadeBody;

#endif
