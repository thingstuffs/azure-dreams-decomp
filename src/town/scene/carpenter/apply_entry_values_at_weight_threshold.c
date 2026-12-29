#include "common.h"
#include "town/scene/record_actions.h"
#include "town/player.h"
#include "town/scene.h"

/* When the enabled buildings weigh at least 3, apply the choice; returns whether that was done. */
s32 apply_entry_values_at_weight_threshold(SceneObjectSet *set, s32 entry_index) {
    s32 check_passed;

    check_passed = 0;
    if (sum_enabled_building_weights() >= 3) {
        check_passed = apply_choice_flag_if_unblocked(set, entry_index) != 0;
    }
    return check_passed;
}
