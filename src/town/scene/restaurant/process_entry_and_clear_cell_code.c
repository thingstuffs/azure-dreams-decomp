#include "common.h"
#include "town/scene/mode_data.h"
#include "town/scene.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/state_data.h"

/* Publishes the selected entry byte and clears it if apply_choice_flag_if_entry_flagged returns nonzero. */
s32 apply_flagged_choice_and_reset_progress(SceneObjectSet *set, s32 entry_index) {
    s32 handlerResult;

    scene_cell_dispatch_code = town_scene_root->event_data[town_scene_root->entry_index].progress.state;
    handlerResult = apply_choice_flag_if_entry_flagged(set, entry_index);
    if (handlerResult != 0) {
        town_scene_root->event_data[town_scene_root->entry_index].progress.state = 0;
    }
    return handlerResult;
}
