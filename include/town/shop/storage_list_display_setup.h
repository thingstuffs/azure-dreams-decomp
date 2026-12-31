#ifndef TOWN_SHOP_STORAGE_LIST_DISPLAY_SETUP_H
#define TOWN_SHOP_STORAGE_LIST_DISPLAY_SETUP_H
/* Set-up of the storage owner menu: its owner and opening update, its display parts and its cursor. */

#include "common.h"
#include "town/shop/storage_menu.h"
#include "shared/item_menu.h"

#include "town/data.h"
extern void init_storage_menu_panel_rectangle(void *);
extern void arrange_ten_objects_in_columns_b(void *);
extern void arrange_storage_item_columns_b(void *);
extern void position_item_menu_side_indicators_c(void *);
void update_storage_open_ramp(StorageMenuObject *object);

void update_storage_cursor_and_fade_indicators(StorageOwner *storage);
void init_storage_owner_menu_parts(StorageMenuObject *obj);
void bind_storage_display_object(StorageMenuObject *object, ObjectNodeHeader *owner);
void init_storage_owner_menu_display(StorageMenuObject *object, ObjectNodeHeader *owner);

#endif
