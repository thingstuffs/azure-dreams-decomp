#include "common.h"
#include "town/player.h"
#include "town/scene/flags.h"
#include "town/scene/record_actions.h"
#include "town/scene.h"

/* Trades the entry flag for the row's script flag: at building weight 2 or more always, at 1 if the check allows.
 * Returns 1 if done. */
s32 apply_entry_values_by_enabled_weight(SceneObjectSet *row, s32 entry_index) {
    s32 result;

    if (sum_enabled_building_weights() >= 2) {
        return replace_entry_flag_with_choice_flag(row, entry_index);
    }
    result = 0;
    if (sum_enabled_building_weights() > 0) {
        result = apply_choice_flag_if_unblocked(row, entry_index) != 0;
    }
    return result;
}
