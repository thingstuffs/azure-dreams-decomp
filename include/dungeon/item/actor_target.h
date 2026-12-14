#ifndef DUNGEON_ITEM_ACTOR_TARGET_H
#define DUNGEON_ITEM_ACTOR_TARGET_H

#include "common.h"

struct ActorRecord;
struct DungeonItemEntry;
struct SpriteFrameState;

/* Actor searches and route-point selection. */
s32 find_linked_object_slot_index(struct ActorRecord *target_value);
void *find_adjacent_actor(struct ActorRecord *entity, u16 x, u16 y);
s32 select_actor_route_target(struct SpriteFrameState *sprite, s32 kind, struct ActorRecord *actor, u16 *out);
/* The input command handler forwards an extra argument in one mode. */
struct DungeonItemEntry *select_item_record_pointer();

void *probe_directional_neighbor(void *entity, s32 x, s32 y, u32 direction);

#endif
