#include "common.h"
#include "town/scene/record_actions.h"
#include "town/scene.h"
#include "town/player.h"

/* If the enabled buildings have a positive total weight, try to apply the chosen row's flag changes; return 1 if they
 * were applied. */
s32 apply_entry_values_if_weight_positive(SceneObjectSet *set, s32 entry_index) {
    s32 check_passed;

    check_passed = 0;
    if (sum_enabled_building_weights() > 0) {
        check_passed = apply_choice_flag_if_unblocked(set, entry_index) != 0;
    }
    return check_passed;
}
