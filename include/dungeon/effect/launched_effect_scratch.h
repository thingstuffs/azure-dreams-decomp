#ifndef DUNGEON_EFFECT_LAUNCHED_EFFECT_SCRATCH_H
#define DUNGEON_EFFECT_LAUNCHED_EFFECT_SCRATCH_H

#include "shared/entity.h"

/* The launch routines query terrain at target and reuse the orientation probe for travel distances. */
typedef struct LaunchedEffectScratch {
    ObjectPosition target;
    s16 probe[3];
    u8 result_gap[2];
    s16 result;
    u16 map_flags;
} LaunchedEffectScratch;

#endif
