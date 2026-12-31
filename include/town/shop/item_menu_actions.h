#ifndef TOWN_SHOP_ITEM_MENU_ACTIONS_H
#define TOWN_SHOP_ITEM_MENU_ACTIONS_H

#include "common.h"
#include "shared/item_menu.h"

/* Body of the item-menu display controller node: create_item_menu_display_controller fills it and installs
 * handle_item_menu_input on it; release_item_menu_display retires it. */
typedef struct ItemMenuInput {
    u8 entry_ids[4]; /* entry ids set when the controller is created */
    ObjectNodeHeader *list_node; /* child display object from create_item_menu_child_at_position */
    ObjectNodeHeader *owner; /* the node of the item menu; its body is an ItemMenuState */
    struct DungeonItemEntry *callback_arg; /* the selected item passed to the entry callback */
    s32 repeat_ticks; /* held-direction repeat counter */
    s32 item_index; /* position of the chosen item in the item menu; stored, not read */
    s32 entry_count;
} ItemMenuInput;

void release_item_menu_object(ItemMenuState *menu_state);

ItemMenuObjectNode *create_item_menu_child_object(ObjectNodeHeader *owner);
ItemMenuObjectNode *create_carried_item_menu(ObjectNodeHeader *owner);

#endif
