#ifndef TOWN_MAP_BURST_PARTICLE_BODY_H
#define TOWN_MAP_BURST_PARTICLE_BODY_H

#include "common.h"

/* Body initialized by spawn_burst_particles_around_origin and advanced by its callback. */
typedef struct TownBurstParticleBody {
    /* PAD: Bytes 0x00-0x0B, 0x12-0x47, 0x4A-0x4B keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_00[0xC];
    s16 target_x;
    s16 target_y;
    s16 target_z;
    u8 pad_12[0x36];
    s16 ticks_left;
    u8 pad_4A[2];
    s16 phase;
} TownBurstParticleBody;

#endif
