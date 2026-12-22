#include "common.h"
#include "shared/object_node.h"
#include "engine/menu.h"
#include "engine/effect.h"


/* Checks sub-state, restores the saved callback and cleans up on a nonzero result, then returns the result. */
s32 run_state_callback_and_restore(MenuSelectionBody *menu)
{
    s32 check_result = call_menu_state_callback(menu);

    if (check_result != 0) {
        NODE_HEADER(menu)->update_callback = menu->saved_callback;
        release_selection_menu_object(NODE_HEADER(menu));
    }
    return check_result;
}
