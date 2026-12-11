#ifndef TOWN_SHOP_ITEM_MENU_OBJECT_LIFECYCLE_G00600_H
#define TOWN_SHOP_ITEM_MENU_OBJECT_LIFECYCLE_G00600_H
/* Item menu object lifecycle declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800B0CB4. */

#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/item_menu.h"
#include "town/shop/item_menu_actions.h"

extern ObjectNodeHeader *allocate_list_node(s32 flags, ObjectNodeHeader **list_head);
#include "slus.h"
extern s32 func_800B0718(void);
extern ObjectNodeHeader *create_floating_number_widget(ObjectNodeHeader *owner, s32 x, s32 y);
#include "town/player/selection_object_action_g00534.h"

/* Functions defined in this translation unit. */
#include "town/shop.h"

#endif
