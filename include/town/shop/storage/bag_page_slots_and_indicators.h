#ifndef TOWN_SHOP_STORAGE_BAG_PAGE_SLOTS_AND_INDICATORS_H
#define TOWN_SHOP_STORAGE_BAG_PAGE_SLOTS_AND_INDICATORS_H

/* Show the alternate storage menu's left and right markers when there is a page in that direction. Set the
 * corresponding end flags when there isn't. */
#include "common.h"
#include "town/shop/storage_menu.h"
#include "slus/card_selection_display_data.h"
#include "slus/item_menu_primary_page_data.h"

void forward_paged_record_data(ItemMenuPart **parts, AlternateStorageOwner *menu);

void fill_paged_menu_slots(AlternateStorageOwner *);
void populate_record_page_entries(AlternateStorageOwner *);

void update_alternate_storage_page_indicators(AlternateStorageOwner *menu);

#endif
