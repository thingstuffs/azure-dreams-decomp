#ifndef DUNGEON_ACTOR_LIFECYCLE_H
#define DUNGEON_ACTOR_LIFECYCLE_H

#include "common.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

s32 refresh_actor_facing_and_lifecycle(struct ActorRecord *body, struct ObjectPosition *position,
                                       struct SpriteFrameState *sprite, struct ActorRecord *actor);
void begin_actor_fade_draw(struct ActorRecord *body, struct ObjectPosition *unused_position,
                           struct SpriteFrameState *sprite, struct ActorRecord *actor);

s16 move_actor_after_in_turn_order(struct ActorRecord *entry, struct ActorRecord *anchor);
s32 update_actor_fade_in(struct ActorRecord *actor, struct ObjectPosition *unused_position,
                         struct SpriteFrameState *sprite);
#endif
