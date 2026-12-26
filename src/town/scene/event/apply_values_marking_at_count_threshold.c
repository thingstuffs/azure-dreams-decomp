#include "town/player.h"
#include "town/scene.h"
#include "town/scene/flags.h"

s32 apply_values_marking_at_count_threshold(SceneObjectSet *set, s32 entry_index) {
    if (get_deepest_floor() >= 25) {
        set_current_entry_script_flag();
    }
    return apply_selected_entry_values(set, entry_index);
}
