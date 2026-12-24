#include "script_symbols.h"
#include "shared/town_root.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/player/state.h"

#include "modules/town_ovl_3fe0d0_p00.h"


/* Selects a data pointer based on queried conditions and the current state index. */
void select_data_pointer_by_conditions(void **out_data) {
    SceneEntryFlagIds condition_ids;
    void *selected_data;

    condition_ids = scene_entry_message_flag_ids;
    if (get_script_flag_mask(F_veld_kill) != 0) {
        selected_data = &get_data_pointer_16400;
    } else if (get_script_flag_mask(sn_open_sekkyo_end) != 0) {
        if (get_script_flag_mask(condition_ids.values[town_scene_root->entry_index]) == 0) {
            selected_data = &get_data_pointer_1691_c;
        } else {
            selected_data = &get_data_pointer_16_a_0_c;
        }
    } else {
        selected_data = select_alternate_data_for_conditions;
    }
    *out_data = selected_data;
}
