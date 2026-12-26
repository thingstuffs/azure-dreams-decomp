#include "common.h"
#include "town/shop.h"
#include "town/shop/item.h"
#include "town/shop/item_menu_cursor_transition_g00601.h"
#include "town/shop/item_menu_scene_state_data.h"

/* Dispatch the callback selected by the byte at the current state offset and return its result. */
s32 dispatch_item_menu_entry_callback(ItemMenuTransition *transition, struct DungeonItemEntry *callback_arg) {
    return item_menu_entry_callbacks[transition->entry_ids[transition->motion.selected_row]](callback_arg);
}
