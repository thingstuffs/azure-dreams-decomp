#include "common.h"
#include "dungeon/effect/particle.h"

/* Callback entry for the directional travel effect. */
void (*const directional_actor_effect_entry_pointer[1])(struct DirectionalEffectWork *, ObjectPosition *, SpriteFrameState *)
    __attribute__((aligned(4))) = {
    update_lobind_spell
};
