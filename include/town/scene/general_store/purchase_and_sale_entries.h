#ifndef TOWN_SCENE_GENERAL_STORE_PURCHASE_AND_SALE_ENTRIES_H
#define TOWN_SCENE_GENERAL_STORE_PURCHASE_AND_SALE_ENTRIES_H
/* Dispatch value handler modes. */

#include "common.h"
#include "shared/dungeon_item_entries.h"

void process_lshop_entries_default(DungeonItemEntry *entries);
void process_lshop_entries_after_header(DungeonItemEntry *entries);

#endif
