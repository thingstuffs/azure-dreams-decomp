#ifndef SLUS_ANIMATION_TICK_DATA_H
#define SLUS_ANIMATION_TICK_DATA_H

#include "common.h"

/* Frame timing scale owned by the resident SLUS program. */
enum AnimationTickScale {
    ANIMATION_ONE_FIELD = 1,
    ANIMATION_TWO_FIELDS = 2
};

extern u8 animation_tick_scale;
extern u8 last_frame_ticks;

#endif
