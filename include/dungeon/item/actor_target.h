#ifndef DUNGEON_ITEM_ACTOR_TARGET_H
#define DUNGEON_ITEM_ACTOR_TARGET_H

#include "common.h"

struct ActorRecord;
struct DungeonItemEntry;
struct SpriteFrameState;

/* Actor searches and route-point selection. */
s16 find_player_familiar_slot(struct ActorRecord *target_value);
s32 select_actor_route_target(struct SpriteFrameState *sprite, s32 kind, struct ActorRecord *actor, u16 *out);
struct DungeonItemEntry *select_item_record_pointer(s32 selector_id);


#endif
