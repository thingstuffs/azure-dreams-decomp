#include "common.h"
#include "dungeon/effect/particle.h"

/* Entry point for Lobind, which aims ahead of the caster and tries to paralyze its target. */
void (*const directional_actor_effect_entry_pointer[1])(struct DirectionalEffectWork *, ObjectPosition *, SpriteFrameState *)
    __attribute__((aligned(4))) = {
    update_lobind_spell
};
