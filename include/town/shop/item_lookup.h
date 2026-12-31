#ifndef TOWN_SHOP_ITEM_LOOKUP_H
#define TOWN_SHOP_ITEM_LOOKUP_H

#include "shared/dungeon_item_entries.h"
#include "shared/game_state.h"

struct ObjectPosition;
struct SpriteFrameState;
struct MovingCollider;
struct TownObjectRecord;
int pick_up_item_if_inventory_has_room(struct TownObjectRecord *object, struct MovingCollider *unused_collider,
                                       struct ObjectPosition *unused_motion, struct SpriteFrameState *unused_sprite,
                                       int *unused_work);
DungeonItemEntry *find_carried_item(int item_id, int item_kind);
s32 sarch_koyaw_free(void);

int find_slot_index_by_address(DungeonItemEntry *target, DungeonItemEntry *slots, int slot_count);

/* TownSlotSnapshot (the 84-byte encoded slot snapshot) is declared in shared/game_state.h. */
extern TownSlotSnapshot town_slot_snapshot;
s32 count_town_items_at_fixed_table_b(void);

#endif
