#ifndef TOWN_SHOP_SHOP_GRID_SELECTION_AND_PAGING_H
#define TOWN_SHOP_SHOP_GRID_SELECTION_AND_PAGING_H
/* Paged selection refresh declarations. */

#include "common.h"

#include "shared/dungeon_item_entries.h"

#include "town/shop/grid_menu.h"

s32 count_leading_typed_records(DungeonItemEntry *entries);
void refresh_paged_selection_state(GridMenuObject *grid);

#endif
