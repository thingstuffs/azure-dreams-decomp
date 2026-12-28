#include "script_symbols.h"
#include "shared/town_root.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/player/state.h"

#include "modules/town_ovl_3fe0d0_p00.h"


/* Stores the function that gives the object sets, chosen by F_veld_kill, sn_open_sekkyo_end and a flag that depends
 * on the scene entry. */
void select_object_set_callback_by_flags(void **out_data) {
    u16 condition_ids[4] = { 0, 1013, 1056, 1099 };
    void *selected_data;

    if (get_script_flag_mask(F_veld_kill) != 0) {
        selected_data = &get_paired_scene_second_object_sets;
    } else if (get_script_flag_mask(sn_open_sekkyo_end) != 0) {
        if (get_script_flag_mask(condition_ids[town_scene_root->entry_index]) == 0) {
            selected_data = &get_data_pointer_1691_c;
        } else {
            selected_data = &get_data_pointer_16_a_0_c;
        }
    } else {
        selected_data = select_first_paired_sets_by_pad00_and_sekkyo_end;
    }
    *out_data = selected_data;
}
