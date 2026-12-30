#ifndef DUNGEON_SPELL_THUNDER_BLADE_H
#define DUNGEON_SPELL_THUNDER_BLADE_H
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "dungeon/effect/mesh.h"
void update_delayed_arc_effect(LinkedEffectControllerBody *, ObjectPosition *);
void create_delayed_arc_trail(ObjectNodeHeader *owner, u16 *context);
#endif
