/* Initialize and resolve event selection with a fallback entry. */
#include "town/scene/player_home/event_selection.h"
#include "town/scene.h"
#include "town/player/state.h"
#include "shared/audio_commands.h"
#include "town/shop/home_rank.h"
#include "town/map/resource.h"

#define HOME_RANK_RESULT_COUNT 4

/* Return the candidate if check_event_value_in_list succeeds, otherwise use find_first_enabled_entry_id. */
s32 choose_valid_entry_or_fallback(s32 candidate) {
    if (check_event_value_in_list(candidate) != 0) {
        return candidate;
    }
    return find_first_enabled_entry_id();
}

/* Restart the entry list. If any entry is enabled, select the first and save its ID or the result of the priority scan. */
void init_event_selection_state(s32 unused, s32 unused_second) {
    town_event_state->entry_index = 0xFF;
    if (count_enabled_town_entries() != 0) {
        town_event_state->selected_entry = reset_event_selection_and_advance();
        town_event_state->selection_mode = HOME_EVENT_SELECTED;
        town_selected_valid_entry[0] = choose_valid_entry_or_fallback(town_event_state->selected_entry);
    } else {
        town_event_state->selection_mode = HOME_EVENT_NO_SELECTION;
    }
}

/* Once F_end_ending_step0 is set, sets the dispatch state to 1 or 2. In state 0 starts the rain, reserves town
 * stream 39, makes home_default_script the default script and returns 1; else prepares the event selection and
 * returns 0. */
s32 start_event_or_init_selection(s32 fallback_first, s32 fallback_second) {
    s16 indexed_values[HOME_RANK_RESULT_COUNT] = { 944, 1296, 1296, 0 };

    if (get_script_flag_mask(F_end_ending_step0) != 0) {
        if (get_script_flag_mask(F_sbs01_pad19) == 0) {
            town_event_state->dispatchState = HOME_DISPATCH_PENDING;
        } else {
            town_event_state->dispatchState = HOME_DISPATCH_COMPLETE;
        }
    }

    if (town_event_state->dispatchState == HOME_DISPATCH_READY) {
        town_scene_root->services->town_rain_in(indexed_values[town_scene_root->services->get_player_homerank(0)],
                                                0x100);
        town_scene_root->services->town_seq_reserve(TOWN_STREAM_STARTUP, AUDIO_PLAY_SEQUENCE);
        town_scene_root->position->default_script = home_default_script;

        if (town_scene_root->services->get_player_homerank(0) == HOME_RANK_FULLY_EXPANDED) {
            *town_scene_root->services->town_map_mod_read_p(0xC20, 0x4A0) = 0x25;
            *town_scene_root->services->town_map_mod_read_p(0xD20, 0x4A0) = 0x25;
        }
        return 1;
    }

    init_event_selection_state(fallback_first, fallback_second);
    return 0;
}
