#ifndef TOWN_SHOP_ITEM_MENU_DISPLAY_LIFECYCLE_G00607_H
#define TOWN_SHOP_ITEM_MENU_DISPLAY_LIFECYCLE_G00607_H
/* Item menu display lifecycle declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800B2F64. */

#include "common.h"
#include "shared/object_node.h"
#include "shared/item_menu.h"
#include "m2c_compat.h"
#include "shared/object_links.h"
#include "town/shop/state.h"
#include "shared/object_flags.h"
#include "town/shop/item_menu_actions.h"

void *bzero(void *, s32);
/* extern */
ObjectNodeHeader *create_item_menu_child_at_position(ObjectNodeHeader *parent, s32 x, s32 y, s32 resource_id,
                                                  s32 resource_data, u8 *entry_ids);
/* extern */
extern M2C_UNK D_800B0490;
/* arg0 in release_item_menu_display */
void release_item_menu_list_object(ObjectNodeHeader *object);
/* extern */


#endif
