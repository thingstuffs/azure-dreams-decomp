#ifndef DUNGEON_EFFECT_PARTICLE_RETURNING_PARTICLE_H
#define DUNGEON_EFFECT_PARTICLE_RETURNING_PARTICLE_H

#include "common.h"

/* Body of a point that starts off its source and accelerates back to it: the constructor saves the source position and
 * sets the acceleration; intensity dims the drawn color and runs down to removal. */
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
