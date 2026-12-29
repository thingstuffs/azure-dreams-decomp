#ifndef TOWN_SHOP_POSITION_OBJECT_INITIALIZATION_G01134_H
#define TOWN_SHOP_POSITION_OBJECT_INITIALIZATION_G01134_H
#include "common.h"
#include "town/event/object_setup.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "town/menu/window.h"
#include "shared/dungeon_moving_views.h"
#include "shared/dungeon_item_entries.h"
#include "town/scene/list_setup.h"


/* UNION: a queue entry is filled item byte by item byte, and moved and cleared as one word. */
typedef union QueuedTownItem {
    DungeonItemEntry item;
    s32 word;
} QueuedTownItem;
/* town_item_respawn_queue holds loose town items between spawns. */
enum TownRespawnQueueSize {
    TOWN_RESPAWN_QUEUE_LAST_INDEX = 19, /* Clear through the final slot and stop shifts before reading past it */
    TOWN_RESPAWN_QUEUE_CAPACITY = 20, /* Discard the oldest item when every respawn slot is occupied */
};

extern QueuedTownItem town_item_respawn_queue[TOWN_RESPAWN_QUEUE_CAPACITY];

struct SpriteFrameState;
void start_item_object_motion(TownObjectRecord *object, TownObjectRecord *collider_owner, ObjectPosition *position, struct SpriteFrameState *unused_sprite);
ObjectNodeHeader *create_item_object_at(DungeonItemEntry *config, ObjectPosition *position);
void clear_town_item_respawn_queue(void);
void enqueue_town_item_for_respawn(DungeonItemEntry *item);
DungeonItemEntry *get_first_town_respawn_item(void);
void dequeue_town_respawn_item(void);
void enqueue_unlinked_item_entries(void);

#endif
