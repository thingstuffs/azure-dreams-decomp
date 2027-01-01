#ifndef DUNGEON_EFFECT_TRAVEL_WARP_EVENT_H
#define DUNGEON_EFFECT_TRAVEL_WARP_EVENT_H

#include "dungeon/effect/spell_effect.h"

/* Activation, fade and cleanup state for update_gaia_shoot_spell. */
typedef struct EventState {
    SpellEffectHeader spell;
    struct WarpPhaseEffectBody *result;
    u8 pad10[0xA];
    s16 tint_restore_ticks;
    s16 post_cue_countdown;
    u8 pad1E[2];
    s16 tint_dimming;
    s16 tint_dim_ticks;
} EventState;

#endif
