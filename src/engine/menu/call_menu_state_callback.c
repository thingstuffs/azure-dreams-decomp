#include "common.h"
#include "dungeon/menu_cache.h"
#include "shared/object_node.h"
#include "engine/menu.h"
#include "slus/data.h"

/* byte flags array indexed by the selected entry (obj->selected_entry) */

#include "engine/menu/state_callback_data.h"
#include "dungeon/menu/state.h"

/* Calls the selected entry's callback with the menu's node and returns its value; flagged entries also get the
 * menu's result, or for result 2 whether the actor mask is 2. */
s32 call_menu_state_callback(MenuSelectionBody *obj) {
    s32 callback_arg = 0;

    if (menu_state_callback_flags[obj->selected_entry] != 0) {
        callback_arg = obj->selected_actor_slot;
        if (callback_arg == MENU_ACTOR_PLAYER) {
            s32 query_result = get_menu_actor_mask();
            query_result ^= MENU_ACTOR_MASK_L2;
            callback_arg = (u32)query_result < 1;
        }
    }

    return menu_state_callbacks[obj->selected_entry](NODE_HEADER(obj), callback_arg);
}
