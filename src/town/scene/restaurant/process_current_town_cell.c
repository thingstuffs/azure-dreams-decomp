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

/* Try the restaurant choice only outside state 2 with F_sbs14_pad21 set, reserving sequence 0x11 if no choice
 * succeeds. Clear progress and the dispatch code on success or fallback code 1. */
s32 apply_sbs14_choice_or_reserve_sequence(SceneObjectSet *set, s32 entry_index) {
    s32 result;
    u8 state;

    state = town_scene_root->event_data[town_scene_root->entry_index].progress.state;
    scene_cell_dispatch_code = state;
    result = 0;
    if ((state != 2) && (get_script_flag_mask(F_sbs14_pad21) != 0)) {
        result = apply_choice_flag_if_unblocked(set, entry_index);
    }
    if (result != 0) {
        town_scene_root->event_data[town_scene_root->entry_index].progress.state = 0;
        scene_cell_dispatch_code = 0;
    } else {
        reserve_town_stream_11();
        if (scene_cell_dispatch_code == 1) {
            town_scene_root->event_data[town_scene_root->entry_index].progress.state = 0;
            scene_cell_dispatch_code = 0;
        }
    }
    return result;
}

