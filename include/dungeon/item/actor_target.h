#ifndef DUNGEON_ITEM_ACTOR_TARGET_H
#define DUNGEON_ITEM_ACTOR_TARGET_H

#include "common.h"

struct ActorRecord;
struct DungeonItemEntry;
struct SpriteFrameState;

/* Actor searches and route-point selection. */
s16 find_player_familiar_slot(struct ActorRecord *actor);
s32 select_actor_route_target(struct SpriteFrameState *sprite, s32 route_room, struct ActorRecord *actor,
                              u16 *facing_flags);

#endif
