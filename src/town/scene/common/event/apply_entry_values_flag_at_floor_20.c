#include "town/player.h"
#include "town/scene.h"
#include "town/scene/flags.h"

s32 apply_entry_values_flag_at_floor_20(SceneObjectSet *set, s32 entry_index) {
    if (get_deepest_floor() >= 20) {
        set_current_entry_script_flag();
    }
    return apply_choice_flag_if_unblocked(set, entry_index);
}
