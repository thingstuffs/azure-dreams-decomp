#include "script_symbols.h"
#include "common.h"
#include "town/scene/mode_data.h"
#include "town/scene/entry_requests.h"
#include "shared/record_ptrs.h"
#include "town.h"
#include "town/scene.h"
#include "shared/town_root.h"
#include "town/data.h"
#include "town/player/state.h"
#include "town/scene/service.h"
#include "town/scene/state_data.h"

/* Cache the progress state and try the choice. On success clear both state copies and set the rescan flag. On
 * failure hide object set 2 and reserve the sound command (-1, -5). */
s32 process_current_cell_and_clear(SceneObjectSet *set, s32 entry_index) {
    u8 hidden_indices[2] = { 2, 0xFF };
    s32 result;

    scene_cell_dispatch_code = town_scene_root->event_data[town_scene_root->entry_index].progress.state;
    result = apply_choice_flag_if_unblocked(set, entry_index);

    if (result != 0) {
        if (get_script_flag_mask(F_sbs14_pad14) == 0) {
            clear_script_flag_bit(F_sbs14_pad08);
            clear_script_flag_bit(F_sbs14_pad09);
        }

        town_scene_root->event_data[town_scene_root->entry_index].progress.state = 0;
        scene_cell_dispatch_code = 0;
        set_scene_entry_flag_k();
    } else {
        mark_indexed_records_8000(restaurant_active_sets, hidden_indices);
        reserve_no_town_sound_command();
    }

    return result;
}
