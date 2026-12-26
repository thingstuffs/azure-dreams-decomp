#include "common.h"
#include "dungeon/effect/directional_actor.h"

/* Callback entry for the directional actor effect. */
void (*const timed_directional_effect_entry_pointer[1])(TimedSpellBody *, ObjectPosition *, SpriteFrameState *)
    __attribute__((aligned(4))) = {
    update_lebind_spell
};
