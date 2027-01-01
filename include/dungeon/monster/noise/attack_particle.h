#ifndef DUNGEON_MONSTER_NOISE_ATTACK_PARTICLE_H
#define DUNGEON_MONSTER_NOISE_ATTACK_PARTICLE_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/action_effects.h"

/* Attack particles always use the attacker as the depth reference. */
typedef struct NoiseAttackParticleBody {
    TimedActorVisualEffectBody visual;
    u8 pad_AC[8];
    s32 initial_value;
} NoiseAttackParticleBody;

void damp_and_fade_effect_sprite(NoiseAttackParticleBody *effect, ObjectPosition *position, SpriteFrameState *sprite);

#endif
