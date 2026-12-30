#include "common.h"
#include "dungeon/spell/lebind/paralysis_and_spiraling_sprites.h"

/* Entry point for the Lebind spell. */
void (*const lebind_entry[1])(TimedSpellBody *, ObjectPosition *, SpriteFrameState *)
    __attribute__((aligned(4))) = {
        update_lebind_spell
    };
