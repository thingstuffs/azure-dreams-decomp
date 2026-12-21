#ifndef DUNGEON_MONSTER_GLACIER_ADVANCE_PARTICLE_WITH_COLLISION_H
#define DUNGEON_MONSTER_GLACIER_ADVANCE_PARTICLE_WITH_COLLISION_H

#include "common.h"
#include "shared/sprite_frame_state.h"

struct ObjectPosition;

typedef struct DirectionalEffectBody {
    /* PAD: Bytes 0x00-0x1D, 0x20-0x4F keep the body layout. No use after node clearing in source or traces. */
    u8 pad_00[0x1E];
    s16 remaining_ticks;
    u8 pad_20[0x30];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 acceleration_x;
    s32 acceleration_y;
    s32 acceleration_z;
} DirectionalEffectBody;


#endif
