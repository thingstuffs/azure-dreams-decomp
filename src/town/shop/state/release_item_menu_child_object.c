#include "common.h"
#include "shared/object_flags.h"
#include "shared/item_menu.h"
#include "engine/item.h"
#include "town/shop/item.h"
#include "town/shop/state.h"

extern s32 D_800814A0;

// Releases what the item menu holds and asks for its removal, if there is one.
void release_item_menu_child_object(ItemMenuObjectNode *menu_node)
{
    ItemMenuObject *menu;

    if (menu_node != 0) {
        menu = &menu_node->menu;
        release_null_terminated_entries(menu_node->menu.allocations);
        clear_item_menu_entry_groups(menu->parts);
        menu_node->header.flags |= NODE_REMOVE;
        D_800814A0 |= OBJECT_REMOVE_PENDING;
    }
}
