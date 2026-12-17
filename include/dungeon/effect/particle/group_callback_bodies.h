#ifndef DUNGEON_EFFECT_PARTICLE_GROUP_CALLBACK_BODIES_H
#define DUNGEON_EFFECT_PARTICLE_GROUP_CALLBACK_BODIES_H

#include "common.h"
#include "shared/entity.h"

typedef struct ScatteredObjectSpawnerBody {
    u8 pad_00[0x10];
    s16 ground_height;
    u8 pad_12[0x36];
    s16 ticks_left;
} ScatteredObjectSpawnerBody;

/* The parent position, facing and lifetime are set by create_two_effect_groups. */
typedef struct JitteredGroupEffectBody {
    ObjectPosition *origin;
    s16 mode;
    s16 ticks_left;
    u8 pad08[0x22];
    s16 facing;
} JitteredGroupEffectBody;

#endif
