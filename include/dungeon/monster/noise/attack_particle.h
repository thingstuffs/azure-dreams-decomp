#ifndef DUNGEON_MONSTER_NOISE_ATTACK_PARTICLE_H
#define DUNGEON_MONSTER_NOISE_ATTACK_PARTICLE_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/action_effects.h"

/* Attack particles always use the attacker as the depth reference. */
typedef struct NoiseAttackParticleBody {
    /* PAD: Bytes 0x00-0x93, 0x98-0x9D, 0xA0-0xA7, 0xAC-0xB3 keep the body layout. Nothing uses them after the node is
     * cleared. The particles leave visual.use_linked_position (0xA2) alone. */
    TimedActorVisualEffectBody visual;
    u8 pad_AC[8];
    s32 initial_value;
} NoiseAttackParticleBody;

void damp_and_fade_effect_sprite(NoiseAttackParticleBody *effect, ObjectPosition *position, SpriteFrameState *sprite);

#endif
