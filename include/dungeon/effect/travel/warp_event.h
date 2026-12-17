#ifndef DUNGEON_EFFECT_TRAVEL_WARP_EVENT_H
#define DUNGEON_EFFECT_TRAVEL_WARP_EVENT_H

#include "dungeon/effect/spell_effect.h"

/* Activation, fade and cleanup state for run_warp_effect_sequence. */
typedef struct EventState {
    SpellEffectHeader spell;
    struct WarpPhaseEffectBody *result;
    u8 pad10[0xA];
    s16 timer1A;
    s16 timer1C;
    u8 pad1E[2];
    s16 mode20;
    s16 timer22;
} EventState;

#endif
