#ifndef DUNGEON_MONSTER_CYCLONE_BOBBING_MOTION_H
#define DUNGEON_MONSTER_CYCLONE_BOBBING_MOTION_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

enum CycloneTravelPhase {
    CYCLONE_TRAVEL = 0,
    CYCLONE_LINGER = 1,
};

/* Three Cyclone creators copy a path into this body and install the bobbing updater. */
typedef struct CycloneBobbingMotionBody {
    s16 state;
    s16 ticks;
    ObjectPosition path;
} CycloneBobbingMotionBody;

void update_cyclone_bobbing_effect(CycloneBobbingMotionBody *motion, ObjectPosition *position,
                                   SpriteFrameState *sprite);

#endif
