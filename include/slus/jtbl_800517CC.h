#ifndef SLUS_JTBL_800517CC_H
#define SLUS_JTBL_800517CC_H

#include "common.h"
#include "shared/sprite_frame_state.h"
extern int D_800814A0;

struct Controller;
typedef struct SineMotionBody {
    struct Controller *parent;
    s16 state;
    u16 timer;
    s16 wait;
    s16 unkA;
    s16 trigger;
} SineMotionBody;

/* Update the effect motion state and detach it from its parent when finished. */


#endif
