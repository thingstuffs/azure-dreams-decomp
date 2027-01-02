#include "common.h"
#include "dungeon/item.h"
#include "dungeon/menu.h"
#include "dungeon/system.h"
#include "dungeon/item_view/name_editor_window.h"

/* Turns the item window off and sets up the menu of its owner for the selected action. Always returns 1. */
s32 disable_item_window_and_init_menu(ItemWindowBody *window) {
    disable_item_window(NODE_HEADER(window));
    open_name_entry_grid(get_item_view_menu(window->owner), window->selected_action);
    return 1;
}
