#include "common.h"
#include "town/scene/record_actions.h"
#include "town/scene.h"
#include "town/player.h"

/* If the enabled buildings weigh 2 or more, try to apply the choice; return 1 if it was applied, else 0. */
s32 apply_entry_values_if_weight_two_plus(SceneObjectSet *set, s32 entry_index) {
    s32 check_passed;

    check_passed = 0;
    if (sum_enabled_building_weights() >= 2) {
        check_passed = apply_choice_flag_if_unblocked(set, entry_index) != 0;
    }
    return check_passed;
}
