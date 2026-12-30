/* Accept the Octopus Dumplings interaction once. On later calls, install_progress_interaction_or_apply installs the
 * follow-up before trying the choice. */
#include "town/scene/general_store/octopus_dumplings_interaction.h"
#include "town/scene.h"
#include "town/player/state.h"

void mark_progress_state_ready(void) {
    town_scene_root->event_data[TOWN_PROGRESS_CHOICE_ENTRY].progress.value = 1;
}

/* Installs an indexed interaction handler and data once, sets its flag, and marks the state ready. */
s32 install_progress_interaction_once(SceneObjectSet *set, s32 index) {
    if ((get_script_flag_mask(F_sbs04_pad03) == 0) && (has_held_or_carried_octopus_dumplings() != 0)) {
        set_script_flag_bit(F_sbs04_pad03);
        set->choices.rows[index].select_response = select_interaction_result_with_refresh;
        set->choices.rows[index].spawn_entries = accepted_progress_spawn_entries;
        mark_progress_state_ready();
    }
    return 0;
}

/* On first acceptance set F_sbs04_pad03, install the response callback and spawns, mark ready and return 0.
 * Otherwise install the follow-up if already accepted, set the entry flag and try the gated choice. */
s32 install_progress_interaction_or_apply(SceneObjectSet *set, s32 index) {
    if ((get_script_flag_mask(F_sbs04_pad03) == 0) && (has_held_or_carried_octopus_dumplings() != 0)) {
        set_script_flag_bit(F_sbs04_pad03);
        set->choices.rows[index].select_response = select_interaction_result_with_refresh;
        set->choices.rows[index].spawn_entries = accepted_progress_spawn_entries;
        mark_progress_state_ready();
        return 0;
    }
    if (get_script_flag_mask(F_sbs04_pad03) != 0) {
        set->choices.rows[index].select_response = select_fur_shop_response_with_floor_override_e;
        set->choices.rows[index].spawn_entries = follow_up_progress_spawn_entries;
    }
    set_script_flag_bit(set->entry_flag);
    return apply_choice_flag_if_unblocked(set, index);
}
