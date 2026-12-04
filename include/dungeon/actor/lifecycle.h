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

s16 check_entity_relation(struct ActorRecord *entry, struct ActorRecord *anchor);
s32 update_actor_fade_in(struct ActorRecord *object, struct ObjectPosition *unused, struct SpriteFrameState *effect);
#endif
