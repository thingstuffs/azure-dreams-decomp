#ifndef ENGINE_EFFECT_SINE_MOTION_EFFECT_H
#define ENGINE_EFFECT_SINE_MOTION_EFFECT_H

#include "common.h"
#include "shared/sprite_frame_state.h"

struct Controller;
typedef struct SineMotionBody {
    struct Controller *parent;
    s16 state;
    s16 timer;
    s16 wait;
    s16 unkA;
    s16 trigger;
} SineMotionBody;


#endif
