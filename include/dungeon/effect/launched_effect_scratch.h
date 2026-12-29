#ifndef DUNGEON_EFFECT_LAUNCHED_EFFECT_SCRATCH_H
#define DUNGEON_EFFECT_LAUNCHED_EFFECT_SCRATCH_H

#include "shared/entity.h"

/* Query terrain at target and reuse the sprite attachment offset for the travel distance on each axis. */
typedef struct LaunchedEffectScratch {
    ObjectPosition target;
    SVECTOR probe;
    s16 facing_flags;
    u16 map_flags;
} LaunchedEffectScratch;

#endif
