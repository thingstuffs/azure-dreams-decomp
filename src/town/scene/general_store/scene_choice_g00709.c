/* Select scene choices and set interaction flags. */
#include "town/scene/scene_choice_g00709.h"
#include "town/scene.h"
#include "town/player/state.h"

/* Sets script flag F_sbs22_pad34. */
void set_sbs22_pad34_flag(void) {
    set_script_flag_bit(F_sbs22_pad34);
}

void prepare_progress_choice_table(void)
{
    SceneObjectSet *choices[2] = { initial_progress_choice_data, ready_progress_choice_data };
    TownProgressEntry *entries = town_scene_root->event_data;

    clear_sbs22_pad04_flag();
    set_sbs22_pad34_flag();
    if (get_script_flag_mask(progress_choice_reset_flag) == 0) {
        clear_script_flag_bit(F_sbs22_pad39);
    }
    selected_progress_choice_data = choices[entries[TOWN_PROGRESS_CHOICE_ENTRY].progress.value];
}
