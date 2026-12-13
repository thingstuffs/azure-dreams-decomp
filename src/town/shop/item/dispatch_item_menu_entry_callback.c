#include "common.h"
#include "town/shop.h"
#include "town/shop/item.h"
#include "town/shop/item_menu_cursor_transition_g00601.h"

typedef s32 (*Func_800B0E0C_Callback)(void *);
extern Func_800B0E0C_Callback item_menu_entry_callbacks[];


/* Dispatch the callback selected by the byte at the current state offset and return its result. */
s32 dispatch_item_menu_entry_callback(ItemMenuTransition *state, struct DungeonItemEntry *callback_arg) {
    return item_menu_entry_callbacks[state->entry_ids[state->end_row]](callback_arg);
}
