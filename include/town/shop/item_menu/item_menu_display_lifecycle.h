#ifndef TOWN_SHOP_ITEM_MENU_ITEM_MENU_DISPLAY_LIFECYCLE_H
#define TOWN_SHOP_ITEM_MENU_ITEM_MENU_DISPLAY_LIFECYCLE_H
/* Item menu display lifecycle declarations. */

#include "common.h"
#include "shared/object_node.h"
#include "shared/item_menu.h"
#include "shared/object_links.h"
#include "town/shop/state.h"
#include "shared/object_flags.h"
#include "town/shop/item_menu_actions.h"
#include "sdk/memory.h"

ObjectNodeHeader *create_item_menu_child_at_position(ObjectNodeHeader *parent, s32 x, s32 y, s32 display_config,
                                                  s32 entry_count, u8 *entry_ids);

void release_item_menu_list_object(ObjectNodeHeader *object);



#endif
