#ifndef DUNGEON_EFFECT_LAUNCHED_EFFECT_SCRATCH_H
#define DUNGEON_EFFECT_LAUNCHED_EFFECT_SCRATCH_H

#include "shared/entity.h"

/* The launch routines query terrain at target and reuse the orientation probe for travel distances. */
typedef struct LaunchedEffectScratch {
    ObjectPosition target;
    SVECTOR probe;
    s16 facing_flags;
    u16 map_flags;
} LaunchedEffectScratch;

#endif
