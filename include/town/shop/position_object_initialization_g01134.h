#ifndef TOWN_SHOP_POSITION_OBJECT_INITIALIZATION_G01134_H
#define TOWN_SHOP_POSITION_OBJECT_INITIALIZATION_G01134_H
/* position object initialization g01134. Shared declarations. */

/* Position object initialization. */
/* Position object initialization declarations. */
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
extern QueuedTownItem shop_record_queue[20];

/* Functions defined in this file. */
struct SpriteFrameState;
void start_item_object_motion(TownObjectRecord *object, TownObjectRecord *state, ObjectPosition *position, struct SpriteFrameState *unused_sprite);
ObjectNodeHeader *create_item_object_at(DungeonItemEntry *config, ObjectPosition *position);
void clear_shop_record_queue(void);
void enqueue_shop_record(DungeonItemEntry *item);
DungeonItemEntry *get_shop_record_queue(void);
void dequeue_shop_record(void);
void enqueue_unlinked_item_entries(void);

#endif
