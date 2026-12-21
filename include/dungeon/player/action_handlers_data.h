#ifndef DUNGEON_PLAYER_ACTION_HANDLERS_DATA_H
#define DUNGEON_PLAYER_ACTION_HANDLERS_DATA_H

#include "common.h"
#include "shared/entity.h"

/* Actor action callbacks receive the four current actor contexts. */
extern ActorActionHandler player_action_handlers[];

/* Entries selected by the linked actor's action identifier. */
void update_player_pickup_pause(ActorRecord *object, ObjectPosition *unused_1,
                                struct SpriteFrameState *unused_2, ActorRecord *unused_3);
void update_timed_actor_action(ActorRecord *object, ObjectPosition *unused_1,
                               struct SpriteFrameState *unused_2, ActorRecord *resource);

#endif
