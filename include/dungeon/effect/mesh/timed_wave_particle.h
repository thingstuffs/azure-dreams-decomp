#ifndef DUNGEON_EFFECT_MESH_TIMED_WAVE_PARTICLE_H
#define DUNGEON_EFFECT_MESH_TIMED_WAVE_PARTICLE_H

/* The timed callback uses ParticleState in src/dungeon/effect/mesh/wave.c. */

#include "common.h"

/* The effect's record; its ObjectNodeHeader sits right before it. */
typedef struct CountdownRecord {
    u16 pad_00;
    s16 ticks_left;
} CountdownRecord;

#endif
