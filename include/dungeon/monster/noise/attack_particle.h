#ifndef DUNGEON_MONSTER_NOISE_ATTACK_PARTICLE_H
#define DUNGEON_MONSTER_NOISE_ATTACK_PARTICLE_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* The attack spawner keeps the actor position as the depth reference for each particle. */
typedef struct NoiseAttackParticleBody {
    /* PAD: Bytes 0x00-0x93, 0x98-0x9D, 0xA0-0xA7, 0xAC-0xB3 keep the body layout. Nothing uses them after the node is cleared. */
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

void damp_and_fade_effect_sprite(NoiseAttackParticleBody *effect, ObjectPosition *position, SpriteFrameState *sprite);

#endif
