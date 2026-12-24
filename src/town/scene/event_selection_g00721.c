/* Initialize and resolve event selection with a fallback entry. */
#include "town/scene/event_selection_g00721.h"
#include "town/scene.h"
#include "town/player/state.h"

/* Return the candidate if check_event_value_in_list succeeds, otherwise use find_first_enabled_entry_id. */
s32 choose_valid_entry_or_fallback(s32 candidate) {
    if (check_event_value_in_list(candidate) != 0) {
        return candidate;
    }
    return find_first_enabled_entry_id();
}

void initialize_event_selection_state(s32 unused, s32 unused_second)
{
    town_event_state->entry_index = 0xFF;
    if (count_enabled_town_entries() != 0) {
        town_event_state->selected_entry = reset_event_selection_and_advance();
        town_event_state->selection_mode = 2;
        town_selected_valid_entry[0] = choose_valid_entry_or_fallback(town_event_state->selected_entry);
    } else {
        town_event_state->selection_mode = 1;
    }
}

/* Applies flag-dependent setup or forwards the arguments to the fallback handler. */
s32 start_event_or_init_selection(s32 fallback_first, s32 fallback_second) {
    EntryConditionValues indexed_values = event_selection_service_values;

    if (get_script_flag_mask(F_end_ending_step0) != 0) {
        if (get_script_flag_mask(F_sbs01_pad19) == 0) {
            town_event_state->dispatchState = 1;
        } else {
            town_event_state->dispatchState = 2;
        }
    }

    if (town_event_state->dispatchState == 0) {
        town_scene_root->services->callback_2EC(indexed_values.value[town_scene_root->services->callback_2D4(0)], 0x100);
        town_scene_root->services->callback_2F8(0x27, 0x200);
        town_scene_root->position->default_script = home_default_script;

        if (town_scene_root->services->callback_2D4(0) == 2) {
            *town_scene_root->services->callback_314(0xC20, 0x4A0) = 0x25;
            *town_scene_root->services->callback_314(0xD20, 0x4A0) = 0x25;
        }
        return 1;
    }

    initialize_event_selection_state(fallback_first, fallback_second);
    return 0;
}
