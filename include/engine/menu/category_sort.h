#ifndef ENGINE_MENU_CATEGORY_SORT_H
#define ENGINE_MENU_CATEGORY_SORT_H

#include "common.h"
#include "shared/dungeon_item_entries.h"

void sort_entries_by_category(DungeonItemEntry **entries);
s32 count_entries_matching_first(DungeonItemEntry **entries);
void stamp_first_matching_entry_ranks(u8 *marks, DungeonItemEntry **entries, s32 match_key);

#endif
