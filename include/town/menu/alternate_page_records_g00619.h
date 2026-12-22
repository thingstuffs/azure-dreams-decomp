#ifndef TOWN_MENU_ALTERNATE_PAGE_RECORDS_G00619_H
#define TOWN_MENU_ALTERNATE_PAGE_RECORDS_G00619_H

/* Update alternate menu page bounds. */
#include "common.h"
#include "town/shop/storage_menu.h"
#include "slus/card_selection_display_data.h"
#include "slus/item_menu_primary_page_data.h"

void forward_paged_record_data(ItemMenuPart **parts, AlternateStorageOwner *object);

void fill_paged_menu_slots(AlternateStorageOwner *);
void populate_record_page_entries(AlternateStorageOwner *);

/* Functions defined in this file. */
void update_alternate_menu_page_bounds(AlternateStorageOwner *obj);

#endif
