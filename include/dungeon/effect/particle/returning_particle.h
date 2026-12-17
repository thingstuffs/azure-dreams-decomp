#ifndef DUNGEON_EFFECT_PARTICLE_RETURNING_PARTICLE_H
#define DUNGEON_EFFECT_PARTICLE_RETURNING_PARTICLE_H

#include "common.h"

/* The constructor initializes the source position and acceleration used by the update and draw callbacks. */
typedef struct ReturningParticleBody {
    u8 pad_00[8];
    s32 color;
    u8 pad_0C[8];
    s16 direction;
    u8 pad_16[0x1C];
    s16 intensity;
    s16 origin_x;
    u16 origin_y;
    u16 origin_z;
    u8 pad_3A[2];
    s32 velocity_x, velocity_y, velocity_z;
    s32 acceleration_x, acceleration_y, acceleration_z;
} ReturningParticleBody;

#endif
