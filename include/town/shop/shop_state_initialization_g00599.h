#ifndef TOWN_SHOP_SHOP_STATE_INITIALIZATION_G00599_H
#define TOWN_SHOP_SHOP_STATE_INITIALIZATION_G00599_H
/* Shop state initialization declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800B0888, CL:town/func_800B0994, CL:town/func_800B09E8, CL:town/func_800B0B44. */

#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "town/shop.h"
#include "town/shop/object.h"

#include "town/shop/paged_selection_refresh_g00598.h"
/* extern */
ObjectNodeHeader *create_floating_number_widget(ObjectNodeHeader *owner, s32 x, s32 y);
/* extern */
void advance_dispatch_when_countdown_expires(GridMenuObject *state_data);

/* Functions defined in this translation unit. */
void save_shop_script_state(struct ShopMenu *shop);
void restore_shop_script_state(struct ShopMenu *shop);
void *open_shop(s32 unused, s32 primary_param, s32 secondary_param, DungeonItemEntry *items);

#endif
