#ifndef DUNGEON_OVL_19134E4_H
#define DUNGEON_OVL_19134E4_H

#include "dungeon/effect/spell_effect.h"

typedef struct Row_818F34E4_S_80024CE4_0 {
    u8 pad_00[0x20];
    ObjectPosition *position_source;
} Row_818F34E4_S_80024CE4_0;

#include "dungeon/effect/motion/decrement_effect_counter_by_twelve.h"
void update_oscillating_fading_effect(BoltBurst *effect, ObjectPosition *position, SpriteFrameState *visual);

#endif
