#include "common.h"
#include "shared/town_building_ids.h"
#include "town/scene.h"
#include "town/scene/flags.h"

/* Returns 0 when the object set stands in the chosen building and the home of the player has not been expanded
 * twice yet, else 1. */
s32 passes_home_level_three_check(struct SceneObjectSet *set, s32 choice_index) {
    s32 too_small;

    if (is_object_set_in_chosen_building(set) != 0) {
        too_small = get_finished_player_home_id() < TOWN_BUILDING_PLAYER_HOME_EXPANDED_2;
        if (too_small != 0) {
            return 0;
        }
    }
    return 1;
}
