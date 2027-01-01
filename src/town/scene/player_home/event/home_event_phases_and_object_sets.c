/* Run the home event phases until one supplies the object sets for the scene. */
#include "shared/item_ids.h"
#include "shared/monster_ids.h"
#include "town/data.h"
#include "town/scene/flags/call_reset_dispatch_state_flags_g01229.h"
#include "town/scene/event/home_opcodes.h"
#include "town/scene/flags.h"
#include "town/player.h"
#include "town/player/state.h"

/* Resets dispatch state and flags, increments the first town event byte, and returns zero. */
SceneObjectSet *advance_event_state_after_reset(void) {
    reset_dispatch_state_and_flags();
    town_event_state->event_phase += 1;
    return NULL;
}

/* Home event step: wait for sn_open_sekkyo_end, then advance the event phase, resetting the dispatch state first if a
 * floor has been reached. */
SceneObjectSet *advance_home_event_after_sekkyo(void) {
    if (get_script_flag_mask(sn_open_sekkyo_end) == 0) {
        return home_open_sekkyo_object_sets;
    }
    if (get_deepest_floor() != 0) {
        reset_dispatch_state_and_flags();
    }
    town_event_state->event_phase += 1;
    return NULL;
}

/* While F_veld_kill is clear or F_end_ending set, returns the object sets for the rank of the house; else resets the
 * dispatch and returns 0. */
SceneObjectSet *get_home_object_sets_or_reset_event(void) {
    if ((get_script_flag_mask(F_veld_kill) == 0) ||
        (get_script_flag_mask(F_end_ending) != 0)) {
        return home_event_rank_object_sets[(town_scene_root->services->get_player_homerank(0))];
    }

    reset_dispatch_state_and_flags();
    town_event_state->event_phase++;
    return NULL;
}

/* Returns the object sets of home_rank_object_sets that get_player_homerank picks. */
SceneObjectSet *get_home_rank_object_sets(void) {
    return home_rank_object_sets[town_scene_root->services->get_player_homerank(0)];
}

/* Update script flags and dispatch opcodes until a handler returns a result. */
void run_event_opcode_script(void) {
    SceneObjectSet *opcode_result;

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
    } while (opcode_result == NULL);
    home_event_active_sets = opcode_result;
    if (get_script_flag_mask(home_event_opcode_reset_flag[0]) == 0) {
        reset_dispatch_state_and_flags();
    }
}

/* Resets the town event dispatch state and response latch and clears five script flags. */
void reset_dispatch_state_and_flags(void) {
    town_event_state->dispatchState = HOME_DISPATCH_READY;
    town_event_state->response_latch = 0;
    clear_script_flag_bit(F_sbs01_pad11);
    clear_script_flag_bit(F_sbs01_pad12);
    clear_script_flag_bit(F_sbs01_pad13);
    clear_script_flag_bit(Ft_home01_rees_once);
    clear_script_flag_bit(F_tw_rain_del);
}
