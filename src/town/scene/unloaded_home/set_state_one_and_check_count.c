#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene.h"
#include "town/player.h"

/* Sets scene_update_state to 1. Returns 1 when at least one of the town selection records is enabled and the deepest
 * floor reached is 20 or more. */
s32 set_state_one_and_check_count(void) {
    scene_update_state = HOME_UPDATE_CHECK_PROGRESS;
    if (count_enabled_town_entries() != 0) {
        if (get_deepest_floor() >= 20) {
            return 1;
        }
    }
    return 0;
}
