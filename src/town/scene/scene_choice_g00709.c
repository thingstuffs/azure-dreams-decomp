/* Select scene choices and set interaction flags. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_80470C64, CL:town/func_80470D04. */
#include "town/scene/scene_choice_g00709.h"
#include "town/scene.h"
#include "town/player/state.h"

/* Calls func_8001A418 with F_sbs22_pad34. */
void invoke_handler_with_code_79_e(void) {
    set_script_flag_bit(F_sbs22_pad34);
}

void prepare_progress_choice_table(void)
{
    void *choices[2] = { &initial_progress_choice_data, &ready_progress_choice_data };
    TownProgressEntry *entries = town_scene_root->event_data;

    invoke_alternate_handler_with_code_780();
    invoke_handler_with_code_79_e();
    if (get_script_flag_mask(progress_choice_reset_flag) == 0) {
        clear_script_flag_bit(F_sbs22_pad39);
    }
    selected_progress_choice_data = choices[entries[TOWN_PROGRESS_CHOICE_ENTRY].value];
}
