#ifndef SHARED_FADE_EFFECT_H
#define SHARED_FADE_EFFECT_H

#include "common.h"
#include "shared/sprite_frame_state.h"

/* Body shared by damped fade callbacks and their effect creators. */
typedef struct DampedFadeBody {
    SpriteColor base_color; /* packed at creation, read as RGB by fade callbacks */
    SpriteColor current; /* the faded colour; the fourth byte is not written */
    s32 color;
    u8 pad0c[0x8];
    u16 angle; /* set by spawn_randomized_directional_effect; no reader identified */
    u8 pad16[0x1c];
    s16 remaining, total;
} DampedFadeBody;

#endif
