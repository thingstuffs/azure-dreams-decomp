#ifndef DUNGEON_EFFECT_PARTICLE_GROWING_TARGET_BURST_H
#define DUNGEON_EFFECT_PARTICLE_GROWING_TARGET_BURST_H

#include "common.h"

struct GrowingTargetSpellBody;

typedef struct GrowingTargetBurstBody {
    struct GrowingTargetSpellBody *parent_effect;
    u8 pad4[0x44];
    u16 timer;
    s16 scale_reset_state;
    u16 state;
} GrowingTargetBurstBody;

#endif
