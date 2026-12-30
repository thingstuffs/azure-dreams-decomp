#include "common.h"
#include "dungeon/spell/lebind/paralysis_and_spiraling_sprites.h"

/* Entry point for the Lebind spell. */
void (*const timed_directional_effect_entry_pointer[1])(TimedSpellBody *, ObjectPosition *, SpriteFrameState *)
    __attribute__((aligned(4))) = {
    update_lebind_spell
};
