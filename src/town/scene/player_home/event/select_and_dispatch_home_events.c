/* Start dispatch event. */
#include "town/scene/player_home/event/selection_and_dispatch.h"
#include "town/scene/event.h"
#include "town/player/state.h"
#include "shared/town_root.h"
#include "shared/audio_commands.h"
#include "town/map/resource.h"

/* In dispatch state 0 picks the next town event, reserves its sequence and returns 1; else returns 0. */
s32 start_dispatch_event(struct SceneObjectSet *unused_set) {
    TownEventArgumentPair16 *event;
    s32 started;

    if (town_event_state->dispatchState == HOME_DISPATCH_READY) {
        select_next_event_state();
        town_event_state->dispatchState++;
        started = 1;
        event = select_event_data_table(town_event_state->dispatchState, town_event_state->selection_mode);
        town_scene_root->services->town_seq_reserve(event->stream_index, event->sequence_command);
    } else {
        started = 0;
    }
    return started;
}

/* Return 0 at dispatch state 2 or higher. Below 2, reserve stream 39 only for the pair (39, 0x200) and return 1. */
s32 continue_town_event_dispatch(void) {
    TownEventArgumentPair16 *event;

    if (town_event_state->dispatchState < HOME_DISPATCH_COMPLETE) {
        event = select_event_data_table(town_event_state->dispatchState,
                                        town_event_state->selection_mode);
        if (event->stream_index == TOWN_STREAM_STARTUP) {
            if (event->sequence_command == AUDIO_PLAY_SEQUENCE) {
                town_scene_root->services->town_seq_reserve(TOWN_STREAM_STARTUP, AUDIO_PLAY_SEQUENCE);
            }
        }
        return 1;
    }
    return 0;
}

/* Returns whether the dispatchState of town_event_state is 2. */
s32 is_dispatch_state_two(void) {
    return town_event_state->dispatchState == HOME_DISPATCH_COMPLETE;
}

/* Chooses the next town event and entry from progress flags, updating one-time event flags. */
void select_next_event_state(void) {
    u8 saved_entry;
    s32 entry_id;
    TownEventState *event_state;

    if ((get_script_flag_mask(F_sero_end) != 0) && (get_script_flag_mask(F_niko_selro_asa) == 0)) {
        set_script_flag_bit(F_niko_selro_asa);
        clear_script_flag_bit(Fp_niko_kenkatyu);
        town_event_state->selection_mode = HOME_EVENT_NIKO_MORNING;
        return;
    }
    if ((get_script_flag_mask(F_s04_niko_step) != 0) && (get_script_flag_mask(F_sbs01_pad18) == 0)) {
        set_script_flag_bit(F_sbs01_pad18);
        town_event_state->selection_mode = HOME_EVENT_NIKO_STEP;
        return;
    }
    if (get_script_flag_mask(F_end_ending) == 0) {
        if ((get_script_flag_mask(F_veldil_dungeon_deatta) != 0) && (get_script_flag_mask(F_sbs01_pad16) == 0)) {
            set_script_flag_bit(F_sbs01_pad16);
            town_event_state->saved_entry = find_first_enabled_entry_id();
        }
        if ((get_script_flag_mask(F_sbs01_pad09) != 0) && (get_script_flag_mask(sn_return_successful) == 0)) {
            event_state = town_event_state;
            saved_entry = event_state->saved_entry;
            if (saved_entry != 0) {
                event_state->selected_entry = saved_entry;
                town_event_state->selection_mode = HOME_EVENT_RETURN_FAILED;
            } else {
                event_state->selection_mode = HOME_EVENT_RETURN_FAILED_EMPTY;
            }
            return;
        }
        if (get_script_flag_mask(F_sbs01_pad09) != 0) {
            event_state = town_event_state;
            saved_entry = event_state->saved_entry;
            if (saved_entry != 0) {
                event_state->selected_entry = saved_entry;
                town_event_state->selection_mode = HOME_EVENT_RETURN_SUCCESS;
            } else {
                event_state->selection_mode = HOME_EVENT_RETURN_SUCCESS_EMPTY;
            }
            return;
        }
        if ((get_script_flag_mask(F_veldil_dungeon_deatta) != 0) && (get_script_flag_mask(F_sbs01_pad09) == 0)) {
            set_script_flag_bit(F_sbs01_pad09);
            event_state = town_event_state;
            saved_entry = event_state->saved_entry;
            if (saved_entry != 0) {
                event_state->selected_entry = saved_entry;
                town_event_state->selection_mode = HOME_EVENT_VELDIL_FIRST;
            } else {
                event_state->selection_mode = HOME_EVENT_VELDIL_FIRST_EMPTY;
            }
            return;
        }
    }
    if (count_enabled_town_entries() != 0) {
        entry_id = find_first_enabled_paired_entry();
        if (entry_id == 0) {
            entry_id = advance_to_next_enabled_entry();
        }
        town_event_state->selected_entry = entry_id;
        town_event_state->selection_mode = HOME_EVENT_SELECTED;
        return;
    }
    if ((get_script_flag_mask(F_selfy_get_tamago) == 0) || (get_script_flag_mask(Ft_niko_love) != 0)) {
        town_event_state->selection_mode = HOME_EVENT_DEFAULT;
        return;
    }
    event_state = town_event_state;
    event_state->selection_mode = HOME_EVENT_NO_SELECTION;
}
