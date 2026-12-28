#include "common.h"
#include "town/scene/record_actions.h"
#include "town/player.h"
#include "town/scene.h"

/* When the enabled buildings weigh at least 3, apply the choice; returns whether that was done. */
s32 apply_entry_values_at_weight_threshold(SceneObjectSet *check_value, s32 check_data) {
    s32 check_passed;

    check_passed = 0;
    if (sum_enabled_building_weights() >= 3) {
        check_passed = apply_choice_flag_if_unblocked(check_value, check_data) != 0;
    }
    return check_passed;
}
