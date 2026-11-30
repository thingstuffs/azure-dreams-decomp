#ifndef DUNGEON_EFFECT_CALLBACKS_API_H
#define DUNGEON_EFFECT_CALLBACKS_API_H

#include "common.h"

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
struct dungeon_long_lived_trap_effect;
void update_actor_motion_and_rendering(struct ActorRecord *actor, struct ObjectPosition *motion, struct SpriteFrameState *render);
void update_long_lived_trap_effect(struct dungeon_long_lived_trap_effect *effect);

#endif
