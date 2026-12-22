#ifndef DUNGEON_ACTOR_CALLBACKS_API_H
#define DUNGEON_ACTOR_CALLBACKS_API_H
#include "common.h"

/* Functions and data declared for other files. */
struct ObjectPosition;
struct MovingCollider;
struct TownObjectRecord;
struct SpriteFrameState;
void update_falling_motion(struct TownObjectRecord *owner, struct MovingCollider *actor, struct ObjectPosition *motion, struct SpriteFrameState *sprite);

#endif
