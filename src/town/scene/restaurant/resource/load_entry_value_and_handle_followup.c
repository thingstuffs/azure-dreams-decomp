#include "script_symbols.h"
#include "common.h"
#include "town/scene/mode_data.h"
#include "town/scene/entry_requests.h"
#include "shared/record_ptrs.h"
#include "town/scene/resource.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town/scene/event.h"
#include "town/scene.h"

#include "town/scene/state_data.h"

/* Applies the choice, resetting the progress state if it succeeds, and reserves town stream 0x11 while F_sbs14_pad20
 * is clear; returns 0. */
s32 apply_flagged_choice_and_reserve_unless_pad20(SceneObjectSet *set, s32 entry_index) {
    scene_cell_dispatch_code = town_scene_root->event_data[town_scene_root->entry_index].progress.state;
    if (apply_choice_flag_if_entry_flagged(set, entry_index) != 0) {
        town_scene_root->event_data[town_scene_root->entry_index].progress.state = 0;
        scene_cell_dispatch_code = 0;
    }
    if (get_script_flag_mask(F_sbs14_pad20) == 0) {
        invoke_callback_event_11();
    }
    return 0;
}
