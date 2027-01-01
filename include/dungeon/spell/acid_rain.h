#ifndef DUNGEON_SPELL_ACID_RAIN_H
#define DUNGEON_SPELL_ACID_RAIN_H

#include "sdk/libgte_matrix.h"
#include "shared/entity.h"
#include "dungeon/effect/spell_effect.h"

/* Spell state for the falling particle field and its timed attack. */
typedef struct FallingParticleFieldSpellBody {
    SpellEffectHeader spell;
    s16 phase_ticks_left;
    u16 particle_flags;
    s16 center_x;
    s16 center_y;
    u16 center_z;
} FallingParticleFieldSpellBody;

/* Particle node body passed to drop_particle_to_terrain_and_spawn_impact. */
typedef struct FallingParticleEffectBody {
    FallingParticleFieldSpellBody *owner;
    u8 pad_04[0x8];
    SVECTOR tail; /* far end of the streak draw_gradient_line_chain projects */
    u8 pad_14[0x8];
    Fixed1616 pos_x;
    Fixed1616 pos_y;
    Fixed1616 pos_z;
    Fixed1616 velocity_x;
    u8 pad_2C[0x4];
    Fixed1616 velocity_z;
    u8 pad_34[0x14];
    s16 ticks_left;
    u8 pad_4A[0x2];
    s16 phase;
} FallingParticleEffectBody;

/* Body of the impact node a falling particle leaves on the ground: the owner whose flags the node's update callback sets. */
typedef struct FallingParticleImpactBody {
    FallingParticleFieldSpellBody *owner;
} FallingParticleImpactBody;

void update_acid_rain_spell(FallingParticleFieldSpellBody *self, ObjectPosition *position);

#endif
