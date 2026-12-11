#include "common.h"
#include "m2c_compat.h"
#include "dungeon/item.h"
#include "dungeon/menu.h"
#include "dungeon/system.h"
#include "dungeon/item/itemwin.h"

s32 get_work_value();                             /* extern */

/* Processes the record header and its resolved value, then returns success. */
s32 clear_inventory_object_and_init_menu(ItemWindowBody *window) {
    disable_item_window(NODE_HEADER(window));
    initialize_menu_object_state(get_work_value(window->owner), window->selected_action);
    return 1;
}
