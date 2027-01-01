#ifndef TOWN_SCENE_GENERAL_STORE_PURCHASE_AND_SALE_ENTRIES_H
#define TOWN_SCENE_GENERAL_STORE_PURCHASE_AND_SALE_ENTRIES_H
/* Dispatch value handler modes. */

#include "common.h"
#include "shared/dungeon_item_entries.h"

void buy_flagged_entries_b(DungeonItemEntry *entries);
void sell_flagged_entries_b(DungeonItemEntry *entries);

#endif
