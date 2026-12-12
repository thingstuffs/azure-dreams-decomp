#ifndef DUNGEON_MONSTER_NOISE_ATTACK_PARTICLE_H
#define DUNGEON_MONSTER_NOISE_ATTACK_PARTICLE_H

#include "common.h"
#include "shared/entity.h"

/* The attack spawner keeps the actor position as the depth reference for each particle. */
typedef struct NoiseAttackParticleBody {
    u8 pad_00[0x94];
    s16 facing;
    s16 remaining;
    u8 pad_98[6];
    s16 initial_count;
    u8 pad_A0[8];
    ObjectPosition *anchor;
    u8 pad_AC[8];
    s32 initial_value;
} NoiseAttackParticleBody;

#endif
