#ifndef TOWN_SHOP_POSITION_OBJECT_INITIALIZATION_G01134_H
#define TOWN_SHOP_POSITION_OBJECT_INITIALIZATION_G01134_H
/* position object initialization g01134. Shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - CL:town/func_800A2ACC, CL:town/func_800A2B1C, CL:town/func_800A2CA4, CL:town/func_800A2D54, PD:town/engine:80100AA0. */

/* Position object initialization. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800A2ACC. */
/* Position object initialization declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800A2ACC. */
#include "common.h"
#include "town/event/object_setup.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "records/Rec_D_800CFCB4.h"
#include "town/menu/window.h"
#include "shared/dungeon_moving_views.h"
#include "shared/dungeon_item_entries.h"
#include "town/scene/list_setup.h"

void D_8009BC44(struct TownObjectRecord *, struct MovingCollider *, struct ObjectPosition *, struct SpriteFrameState *);

/* The queue shifts whole aligned words and fills each item byte separately. */
typedef struct QueuedTownItem {
    DungeonItemEntry item;
} __attribute__((aligned(4))) QueuedTownItem;
extern QueuedTownItem shop_record_queue[20];

/* Functions defined in this translation unit. */
struct SpriteFrameState;
void start_item_object_motion(TownObjectRecord *object, TownObjectRecord *state, ObjectPosition *position, struct SpriteFrameState *unused_render);
ObjectNodeHeader *create_item_object_at(DungeonItemEntry *config, ObjectPosition *position);
void clear_shop_record_queue(void);
void enqueue_shop_record(DungeonItemEntry *record);
DungeonItemEntry *get_shop_record_queue(void);
void dequeue_shop_record(void);
void enqueue_unlinked_item_entries(void);

#endif
