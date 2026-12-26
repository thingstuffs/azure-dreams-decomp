/* Prepare progress interactions. */
#include "town/scene/progress_interaction_g00708.h"
#include "town/scene.h"
#include "town/player/state.h"

void mark_progress_state_ready(void) {
    town_scene_root->event_data[TOWN_PROGRESS_CHOICE_ENTRY].progress.value = 1;
}

/* Installs an indexed interaction handler and data once, sets its flag, and marks the state ready. */
s32 install_progress_interaction_once(SceneObjectSet *set, s32 index) {
    if ((get_script_flag_mask(F_sbs04_pad03) == 0) && (check_progress_interaction_accepted() != 0)) {
        set_script_flag_bit(F_sbs04_pad03);
        set->choices.rows[index].text = select_interaction_result_with_refresh;
        set->choices.rows[index].value = &accepted_progress_interaction_data;
        mark_progress_state_ready();
    }
    return 0;
}

/* Installs the first interaction handler once, then selects the follow-up handler and dispatches it. */
s32 install_progress_interaction_or_apply(SceneObjectSet *set, s32 index) {
    if ((get_script_flag_mask(F_sbs04_pad03) == 0) && (check_progress_interaction_accepted() != 0)) {
        set_script_flag_bit(F_sbs04_pad03);
        set->choices.rows[index].text = select_interaction_result_with_refresh;
        set->choices.rows[index].value = &accepted_progress_interaction_data;
        mark_progress_state_ready();
        return 0;
    }
    if (get_script_flag_mask(F_sbs04_pad03) != 0) {
        set->choices.rows[index].text = lookup_entry_with_fallback_e;
        set->choices.rows[index].value = &follow_up_progress_interaction_data;
    }
    set_script_flag_bit(set->entry_flag);
    return apply_selected_entry_values(set, index);
}
