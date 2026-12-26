#include "town/player.h"
#include "town/player/script_flags.h"
#include "town/scene/record_actions.h"
#include "town/scene.h"

s32 apply_record_value_when_enabled(SceneObjectSet *set, s32 entry_index) {
    if (get_deepest_floor() != 0) {
        set_script_flag_bit(set->entry_flag);
    }
    return apply_selected_entry_values(set, entry_index);
}
