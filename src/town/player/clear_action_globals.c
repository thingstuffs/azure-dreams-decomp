#include "common.h"
#include "town/player.h"
#include "town/shop/item_menu_scene_state_data.h"

#include "town/data.h"

/* Ends the item menu request and lets go of the camera target. */
void clear_action_globals(void) {
    item_menu_scene_state.phase = 0;
    script_camera_target_slot = 0;
}
