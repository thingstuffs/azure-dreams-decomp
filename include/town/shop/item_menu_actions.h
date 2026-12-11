#ifndef TOWN_SHOP_ITEM_MENU_ACTIONS_H
#define TOWN_SHOP_ITEM_MENU_ACTIONS_H

#include "common.h"
#include "shared/item_menu.h"

/* Body of the item-menu display controller node: create_item_menu_display_controller fills it and installs
 * handle_item_menu_input on it; release_item_menu_display retires it. */
typedef struct ItemMenuInput {
    u8 entry_ids[4]; /* entry flags set when the controller is created */
    ObjectNodeHeader *object; /* child display object from create_item_menu_child_at_position */
    ItemMenuStateNode *owner;
    void *callback_arg; /* the creator's configuration address, passed as the entry callbacks' argument */
    s32 repeat_ticks; /* held-direction repeat counter */
    s32 display_config;
    s32 init_result;
} ItemMenuInput;

void release_item_menu_object(ItemMenuParameters *parameters);
/* Code-address alias installed by set_item_menu_secondary_handler. */


ItemMenuObjectNode *create_item_menu_child_object(ItemMenuStateNode *owner);
ItemMenuObjectNode *func_800B3924(ItemMenuStateNode *owner);

#endif
