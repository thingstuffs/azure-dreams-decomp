#ifndef DUNGEON_EFFECT_CALLBACKS_API_H
#define DUNGEON_EFFECT_CALLBACKS_API_H

#include "common.h"
#include "dungeon/effect.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
struct dungeon_long_lived_trap_effect;
void update_uneven_ground_trap(struct dungeon_long_lived_trap_effect *effect);

#endif
