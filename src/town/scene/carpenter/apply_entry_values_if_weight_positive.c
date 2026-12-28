#include "common.h"
#include "town/scene/record_actions.h"
#include "town/scene.h"
#include "town/player.h"

/* If the enabled buildings have a positive total weight, try to apply the chosen row's flag changes; return 1 if they
 * were applied. */
s32 apply_entry_values_if_weight_positive(SceneObjectSet *check_value, s32 check_data) {
    s32 check_passed;

    check_passed = 0;
    if (sum_enabled_building_weights() > 0) {
        check_passed = apply_choice_flag_if_unblocked(check_value, check_data) != 0;
    }
    return check_passed;
}
