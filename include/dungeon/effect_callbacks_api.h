#ifndef DUNGEON_EFFECT_CALLBACKS_API_H
#define DUNGEON_EFFECT_CALLBACKS_API_H

#include "common.h"
#include "dungeon/effect.h"

/* Functions and data declared for other files. */
struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
struct dungeon_long_lived_trap_effect;
void update_long_lived_trap_effect(struct dungeon_long_lived_trap_effect *effect);

#endif
