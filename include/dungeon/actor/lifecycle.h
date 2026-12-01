#ifndef DUNGEON_ACTOR_LIFECYCLE_H
#define DUNGEON_ACTOR_LIFECYCLE_H

#include "common.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

s32 refresh_actor_facing_and_lifecycle(struct ActorRecord *animation, struct ObjectPosition *position,
    struct SpriteFrameState *sprite, struct ActorRecord *entity);
void begin_actor_fade_draw(struct ActorRecord *object_state, struct ObjectPosition *unused_position,
    struct SpriteFrameState *properties, struct ActorRecord *status);

#endif
