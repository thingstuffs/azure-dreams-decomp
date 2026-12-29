#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/state_data.h"
#include "town/player/script_flags.h"
#include "town/scene/record_actions.h"
#include "town/scene.h"

s32 reset_progress_and_apply_choice(SceneObjectSet *set, s32 entry_index) {
    set_script_flag_bit(set->entry_flag);
    town_scene_root->event_data[town_scene_root->entry_index].progress.state = 0;
    return apply_choice_flag_if_unblocked(set, entry_index);
}
