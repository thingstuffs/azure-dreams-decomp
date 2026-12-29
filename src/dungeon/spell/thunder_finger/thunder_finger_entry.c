#include "common.h"
#include "dungeon/effect/particle/create_display_spawner_effect.h"


void (*const palette_particle_transition_entry_pointer[1])(struct PaletteTransitionSpellBody *, ObjectPosition *, SpriteFrameState *) __attribute__((aligned(4))) = {
    update_thunder_finger_spell
};
