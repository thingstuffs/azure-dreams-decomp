#include "script_symbols.h"
#include "common.h"
#include "town/scene/mode_data.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/state_data.h"
#include "town/scene/record_actions.h"
#include "town/scene.h"
#include "town/player/state.h"
#include "town/scene/event.h"

/* Dispatches the current cell's action and clears its status after completion or a status-1 fallback. */
s32 apply_sbs14_choice_or_reserve_sequence(SceneObjectSet *input_value, s32 entry_index) {
    s32 result;
    u8 state;

    state = town_scene_root->event_data[town_scene_root->entry_index].progress.state;
    scene_cell_dispatch_code = state;
    result = 0;
    if ((state != 2) && (get_script_flag_mask(F_sbs14_pad21) != 0)) {
        result = apply_choice_flag_if_unblocked(input_value, entry_index);
    }
    if (result != 0) {
        town_scene_root->event_data[town_scene_root->entry_index].progress.state = 0;
        scene_cell_dispatch_code = 0;
    } else {
        invoke_callback_event_11();
        if (scene_cell_dispatch_code == 1) {
            town_scene_root->event_data[town_scene_root->entry_index].progress.state = 0;
            scene_cell_dispatch_code = 0;
        }
    }
    return result;
}

