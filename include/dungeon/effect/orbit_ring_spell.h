#ifndef DUNGEON_EFFECT_ORBIT_RING_SPELL_H
#define DUNGEON_EFFECT_ORBIT_RING_SPELL_H

#include "dungeon/effect/spell_effect.h"
#include "shared/object_node.h"

/* The sprite flies to the target or straight ahead if there is none. At the target, ten sprites rise around a ring,
 * picking a new random angle each time they restart. */
typedef struct OrbitRingSpell {
    SpellEffectHeader effect;
    s16 reserved_0c;
    s16 direction;
    s16 timer;
    s16 duration;
    s16 child_updates;
    s16 spin;
    s16 orbit;
    s16 reserved_1a;
    ObjectNodeHeader *trail;
    ObjectNodeHeader *ring;
    ObjectNodeHeader *orbs[10];
} OrbitRingSpell;

#endif
