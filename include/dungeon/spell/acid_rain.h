#ifndef DUNGEON_SPELL_ACID_RAIN_H
#define DUNGEON_SPELL_ACID_RAIN_H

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

void update_acid_rain_spell(FallingParticleFieldSpellBody *self, ObjectPosition *position);

#endif
