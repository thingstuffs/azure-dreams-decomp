#ifndef TOWN_ITEM_CARRIED_ITEM_REMOVAL_BY_POINTER_H
#define TOWN_ITEM_CARRIED_ITEM_REMOVAL_BY_POINTER_H
#include "town.h"
/* Item pointer removal declarations. */

#include "common.h"

#include "shared/dungeon_item_entries.h"

s32 find_value_index_or_count(DungeonItemEntry **items, DungeonItemEntry *target_item, s32 count);

#endif
