#ifndef DUNGEON_EFFECT_PARTICLE_GROUP_CALLBACK_BODIES_H
#define DUNGEON_EFFECT_PARTICLE_GROUP_CALLBACK_BODIES_H

#include "common.h"
#include "shared/entity.h"
#include "dungeon/effect/spell_effect.h"

typedef struct ScatteredObjectSpawnerBody {
    /* PAD: Bytes 0x00-0x0F, 0x12-0x47 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x10];
    s16 ground_height;
    u8 pad_12[0x36];
    s16 ticks_left;
} ScatteredObjectSpawnerBody;

/* The parent position, facing and lifetime are set by create_two_effect_groups. */
typedef struct JitteredGroupEffectBody {
    /* PAD: Bytes 0x08-0x29 keep the body layout. Nothing uses them after the node is cleared. */
    ObjectPosition *origin;
    s16 mode;
    s16 ticks_left;
    u8 pad08[0x22];
    s16 facing;
} JitteredGroupEffectBody;

/* The module names the strike by its own tag. Both groups of particles
 * signal the shared timer record while their animations are active. */
typedef struct DistortionStrikeSpellBody {
    TimedSpellBody timed;
} DistortionStrikeSpellBody;

typedef struct HomingShrinkParticle {
    TimedSpellBody *spell;
} HomingShrinkParticle;

typedef struct HomingBrightenParticle {
    TimedSpellBody *spell;
    u8 pad_04[8];
    s16 target_x;
    s16 target_y;
    s16 target_z;
} HomingBrightenParticle;

#endif
