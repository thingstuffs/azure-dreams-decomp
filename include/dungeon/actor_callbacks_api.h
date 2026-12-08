#ifndef DUNGEON_ACTOR_CALLBACKS_API_H
#define DUNGEON_ACTOR_CALLBACKS_API_H
#include "common.h"

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
struct ObjectPosition;
struct MovingCollider;
struct TownObjectRecord;
struct SpriteFrameState;
void update_falling_motion(struct TownObjectRecord *owner, struct MovingCollider *actor, struct ObjectPosition *motion, struct SpriteFrameState *sprite);

#endif
