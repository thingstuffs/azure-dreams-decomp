#include "common.h"
#include "dungeon/effect/directional_actor.h"

/* Entry point for the Lebind spell. */
void (*const timed_directional_effect_entry_pointer[1])(TimedSpellBody *, ObjectPosition *, SpriteFrameState *)
    __attribute__((aligned(4))) = {
    update_lebind_spell
};
