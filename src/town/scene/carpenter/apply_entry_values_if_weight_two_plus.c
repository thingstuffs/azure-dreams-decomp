#include "common.h"
#include "town/scene/record_actions.h"
#include "town/scene.h"
#include "town/player.h"

/* If the enabled buildings weigh 2 or more, try to apply the choice; return 1 if it was applied, else 0. */
s32 apply_entry_values_if_weight_two_plus(SceneObjectSet *check_value, s32 check_data) {
    s32 check_passed;

    check_passed = 0;
    if (sum_enabled_building_weights() >= 2) {
        check_passed = apply_choice_flag_if_unblocked(check_value, check_data) != 0;
    }
    return check_passed;
}
