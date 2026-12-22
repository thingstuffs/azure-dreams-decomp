#ifndef TOWN_SHOP_ITEM_LOOKUP_H
#define TOWN_SHOP_ITEM_LOOKUP_H

#include "shared/dungeon_item_entries.h"
#include "shared/game_state.h"

struct ObjectPosition;
struct SpriteFrameState;
struct TownObjectRecord;
int remove_object_if_item_found(struct TownObjectRecord *object, struct TownObjectRecord *subject, struct ObjectPosition *motion,
                                struct SpriteFrameState *sprite, int *work);
DungeonItemEntry *find_item_by_kind_and_type(int item_kind, int item_type);
int find_first_vacant_record(const TownSlotSnapshot *records, int count);
s32 sarch_koyaw_free(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);

int find_slot_index_by_address(DungeonItemEntry *target, DungeonItemEntry *slots, int slot_count);

/* TownSlotSnapshot (the 84-byte encoded slot snapshot) is declared in shared/game_state.h. */
extern TownSlotSnapshot town_slot_snapshot;

#endif
