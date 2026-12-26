/* Call reset dispatch state flags. */
#include "shared/item_ids.h"
#include "shared/monster_ids.h"
#include "town/data.h"
#include "town/scene/flags/call_reset_dispatch_state_flags_g01229.h"
#include "town/scene/event/home_opcodes.h"
#include "town/scene/flags.h"
#include "town/player.h"
#include "town/player/state.h"

/* Resets dispatch state and flags, increments the first town event byte, and returns zero. */
void *advance_event_state_after_reset(void) {
    reset_dispatch_state_and_flags();
    town_event_state->event_phase += 1;
    return 0;
}

/* Shop tick: on an idle counter, run the 0x1E82C check and bump the pending count. */
void *tick_shop_event_state(void) {
    if (get_script_flag_mask(sn_open_sekkyo_end) == 0) {
        return home_open_sekkyo_pending_result;
    }
    if (get_deepest_floor() != 0) {
        reset_dispatch_state_and_flags();
    }
    town_event_state->event_phase += 1;
    return (u8 *)0;
}

/* Town state query: when flag 0x1391 is clear or flag 0xA2 is set, return the table entry the object's 0x2D4 callback picks; otherwise run the fallback and bump its counter. */
void *query_event_state_or_reset(void)
{
    if ((get_script_flag_mask(F_veld_kill) == 0) ||
        (get_script_flag_mask(F_end_ending) != 0)) {
        return home_event_state_responses[(town_scene_root->services->get_player_homerank(0))];
    }

    reset_dispatch_state_and_flags();
    town_event_state->event_phase++;
    return 0;
}

/* Return the table value selected by the callback at offset 0x2D4. */
void *get_callback_selected_table_value(void) {
    return home_callback_selected_values[town_scene_root->services->get_player_homerank(0)];
}

/* Update script flags and dispatch opcodes until a handler returns a result. */
void run_event_opcode_script(s32 setup_arg0, s32 setup_arg1, s32 setup_arg2, s32 setup_arg3) {
    void *opcode_result;

    process_history_entries_by_mode();
    if (get_script_flag_mask(F_end_ending_step0) != 0) {
        if (get_script_flag_mask(F_guy_sword_pickup) == 0) {
            set_script_flag_bit(F_sbs01_pad20);
        } else {
            clear_script_flag_bit(F_sbs01_pad20);
        }
        if (get_script_flag_mask(F_ultima_egg_pickup) == 0) {
            if (town_scene_root->services->serch_item_plown(MONSTER_HIKEWNE, ITEM_KIND_EGG) != 0) {
                set_script_flag_bit(F_ultima_egg_pickup);
                clear_script_flag_bit(F_sbs01_pad21);
            } else {
                set_script_flag_bit(F_sbs01_pad21);
            }
        } else {
            clear_script_flag_bit(F_sbs01_pad21);
        }
    } else {
        clear_script_flag_bit(F_sbs01_pad20);
        clear_script_flag_bit(F_sbs01_pad21);
    }
    town_event_state = &town_scene_root->event_data[1].event;
    do {
        opcode_result = home_event_opcode_handlers[town_event_state->event_phase]();
    } while (opcode_result == 0);
    home_event_opcode_results[0] = opcode_result;
    if (get_script_flag_mask(home_event_opcode_reset_flag[0]) == 0) {
        reset_dispatch_state_and_flags();
    }
}

/* Clear two state bytes and process five fixed identifiers. */
void reset_dispatch_state_and_flags(void) {
    town_event_state->dispatchState = 0;
    town_event_state->response_latch = 0;
    clear_script_flag_bit(F_sbs01_pad11);
    clear_script_flag_bit(F_sbs01_pad12);
    clear_script_flag_bit(F_sbs01_pad13);
    clear_script_flag_bit(Ft_home01_rees_once);
    clear_script_flag_bit(F_tw_rain_del);
}
