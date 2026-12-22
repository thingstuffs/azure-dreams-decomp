#ifndef DUNGEON_PLAYER_OBJECT_PENDING_ACTIVITY_H
#define DUNGEON_PLAYER_OBJECT_PENDING_ACTIVITY_H

#include "common.h"

struct ActorRecord;
s32 has_pending_dungeon_activity(struct ActorRecord *unused_actor);
s32 has_pending_actor_or_turn_action(struct ActorRecord *unused_actor);

#endif
