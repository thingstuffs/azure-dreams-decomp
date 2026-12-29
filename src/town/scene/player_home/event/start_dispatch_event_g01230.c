/* Start dispatch event. */
#include "town/scene/event/start_dispatch_event_g01230.h"
#include "town/scene/event.h"
#include "town/player/state.h"
#include "shared/town_root.h"
#include "shared/audio_commands.h"

/* In dispatch state 0 picks the next town event, reserves its sequence and returns 1; else returns 0. */
s32 start_dispatch_event(struct SceneObjectSet *unused_set) {
    TownEventArgumentPair16 *event;
    s32 started;

    if (town_event_state->dispatchState == 0) {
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

/* In a dispatch state below 2 returns 1, and reserves town stream 39 if the event's sequence is that one; else
 * returns 0. */
s32 continue_town_event_dispatch(void) {
    TownEventArgumentPair16 *event;

    if (town_event_state->dispatchState < 2) {
        event = select_event_data_table(town_event_state->dispatchState,
                              town_event_state->selection_mode);
        if (event->stream_index == 0x27) {
            if (event->sequence_command == 0x200) {
                town_scene_root->services->town_seq_reserve(0x27, AUDIO_PLAY_SEQUENCE);
            }
        }
        return 1;
    }
    return 0;
}

/* Returns whether the dispatchState of town_event_state is 2. */
s32 is_dispatch_state_two(void) {
    return town_event_state->dispatchState == 2;
}

/* Chooses the next town event and entry from progress flags, updating one-time event flags. */
void select_next_event_state(void) {
    u8 saved_entry;
    s32 entry_id;
    TownEventState *event_state;

    if ((get_script_flag_mask(F_sero_end) != 0) && (get_script_flag_mask(F_niko_selro_asa) == 0)) {
        set_script_flag_bit(F_niko_selro_asa);
        clear_script_flag_bit(Fp_niko_kenkatyu);
        town_event_state->selection_mode = 9;
        return;
    }
    if ((get_script_flag_mask(F_s04_niko_step) != 0) && (get_script_flag_mask(F_sbs01_pad18) == 0)) {
        set_script_flag_bit(F_sbs01_pad18);
        town_event_state->selection_mode = 10;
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
                town_event_state->selection_mode = 7;
            } else {
                event_state->selection_mode = 8;
            }
            return;
        }
        if (get_script_flag_mask(F_sbs01_pad09) != 0) {
            event_state = town_event_state;
            saved_entry = event_state->saved_entry;
            if (saved_entry != 0) {
                event_state->selected_entry = saved_entry;
                town_event_state->selection_mode = 5;
            } else {
                event_state->selection_mode = 6;
            }
            return;
        }
        if ((get_script_flag_mask(F_veldil_dungeon_deatta) != 0) && (get_script_flag_mask(F_sbs01_pad09) == 0)) {
            set_script_flag_bit(F_sbs01_pad09);
            event_state = town_event_state;
            saved_entry = event_state->saved_entry;
            if (saved_entry != 0) {
                event_state->selected_entry = saved_entry;
                town_event_state->selection_mode = 3;
            } else {
                event_state->selection_mode = 4;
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
        town_event_state->selection_mode = 2;
        return;
    }
    if ((get_script_flag_mask(F_selfy_get_tamago) == 0) || (get_script_flag_mask(Ft_niko_love) != 0)) {
        town_event_state->selection_mode = 0;
        return;
    }
    event_state = town_event_state;
    event_state->selection_mode = 1;
}
