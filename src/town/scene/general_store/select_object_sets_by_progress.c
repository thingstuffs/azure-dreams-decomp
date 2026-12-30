/* Select scene choices and set interaction flags. */
#include "town/scene/general_store/prepare_progress_choice_table.h"
#include "town/scene.h"
#include "town/player/state.h"

/* Sets script flag F_sbs22_pad34. */
void set_script_flag_sbs22_pad34(void) {
    set_script_flag_bit(F_sbs22_pad34);
}

void prepare_progress_choice_table(void) {
    SceneObjectSet *choices[2] = { general_store_initial_object_sets, general_store_ready_object_sets };
    TownProgressEntry *entries = town_scene_root->event_data;

    clear_script_flag_sbs22_pad04();
    set_script_flag_sbs22_pad34();
    if (get_script_flag_mask(progress_choice_reset_flag) == 0) {
        clear_script_flag_bit(F_sbs22_pad39);
    }
    general_store_active_sets = choices[entries[TOWN_PROGRESS_CHOICE_ENTRY].progress.value];
}
