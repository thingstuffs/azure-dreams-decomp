#include "town/player.h"
#include "town/player/script_flags.h"
#include "town/scene/record_actions.h"
#include "town/scene.h"

s32 mark_floor_reached_and_apply_choice(SceneObjectSet *set, s32 entry_index) {
    if (get_deepest_floor() != 0) {
        set_script_flag_bit(set->entry_flag);
    }
    return apply_choice_flag_if_unblocked(set, entry_index);
}
