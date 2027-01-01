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
void select_object_set_callback_by_flags(SceneObjectSet *(**getter_out)()) {
    u16 condition_ids[4] = { 0, F_sbs01_pad00, F_sbs02_pad00, F_sbs03_pad00 };
    SceneObjectSet *(*set_getter)();

    if (get_script_flag_mask(F_veld_kill) != 0) {
        set_getter = &get_paired_scene_second_object_sets;
    } else if (get_script_flag_mask(sn_open_sekkyo_end) != 0) {
        if (get_script_flag_mask(condition_ids[town_scene_root->entry_index]) == 0) {
            set_getter = &get_third_object_sets;
        } else {
            set_getter = &get_paired_scene_fourth_object_sets;
        }
    } else {
        set_getter = select_first_sets_by_pad00_and_sekkyo_end;
    }
    *getter_out = set_getter;
}
