#include "town/data.h"
#include "script_symbols.h"
#include "shared/town_event_state.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/dialogue.h"
#include "town/player.h"
#include "town/player/state.h"
#include "town/scene/event/home_responses.h"



/* Pick the next town dialogue line from the progress flags and money, marking each line seen as it is used. */
s8 *select_next_dialogue_line(void) {
    s32 initial;
    s32 state_one;
    s32 state_five;
    s32 state_zero;
    s32 value;

    initial = 0;
    if (get_script_flag_mask(Ft_home01_rees_once) == 0) {
        set_script_flag_bit(Ft_home01_rees_once);
    } else {
        initial = 1;
    }

    if (get_script_flag_mask(initial) == 0 && get_town_state_count() != 0) {
        TownResourceContext *root;
        TownEventState *state;

        if (get_town_state_count() >= 5) {
            if (get_script_flag_mask(Ftt_fkoya_isaku_scene00_first) == 0) {
                if (get_script_flag_mask(F_ie_huusya_no_sasoi_once) == 0) {
                    set_script_flag_bit(F_ie_huusya_no_sasoi_once);
                    return home_huusya_first_response;
                }
                return home_huusya_repeat_response;
            }
        }

        if (get_script_flag_mask(Ftt_fkoya_isaku_scene01_ok) != 0) {
            if (get_script_flag_mask(F_sbs13_pad04) == 0) {
                if (get_script_flag_mask(F_sbs13_pad02) == 0) {
                    if (get_script_flag_mask(F_ie_pool_no_sasoi_once) == 0) {
                        set_script_flag_bit(F_ie_pool_no_sasoi_once);
                        return home_pool_first_response;
                    }
                    return home_pool_repeat_response;
                }
            }
        }

        if (town_scene_root->town_state->unk_2D68 >= 10000U) {
            if (get_script_flag_mask(F_sb22_goods_first) == 0) {
                return home_goods_first_response;
            }
        }

        root = town_scene_root;
        if (root->town_state->unk_2D68 >= 20000U) {
            if ((root->services->callback_2D4)(0) == 0) {
                return D_8001688A;
            }
        }

        value = town_scene_root->services->callback_2D4(0);
        if (value > 0) {
            GameState *town = town_scene_root->town_state;
            if (town->building_slots[2][0] != 0x12 && town->building_slots[2][1] != 0x12) {
                if (get_script_flag_mask(F_ie_otera_no_sasoi_once) == 0) {
                    set_script_flag_bit(F_ie_otera_no_sasoi_once);
                    return home_temple_first_response;
                }
            }
        }

        state = town_event_state;
        state_zero = state->event_phase;
        if (state_zero == 2) {
            state_five = state->selection_mode;
            if (state_five == state_zero) {
                state_one = state->dispatchState;
                if (state_one == 1) {
                    if (town_scene_root->services->callback_2D4(0) == state_five) {
                        if (count_listed_enabled_records() >= 3) {
                            return home_multi_entry_response;
                        }
                        if (count_listed_enabled_records() == state_one) {
                            TownEventState *phase;

                            phase = town_event_state;
                            value = phase->selected_entry;
                            if (value == state_one) {
                                return home_selected_entry_1_response;
                            }
                            if (value == state_five) {
                                return home_selected_entry_2_response;
                            }
                            if (value == 3) {
                                return home_selected_entry_3_response;
                            }
                            if (value == 6) {
                                return home_selected_entry_6_response;
                            }
                        }
                    } else {
                        TownEventState *phase;

                        phase = town_event_state;
                        value = phase->selected_entry;
                        if (value == state_one) {
                            return home_selected_entry_1_response;
                        }
                        if (value == state_five) {
                            return home_selected_entry_2_response;
                        }
                        if (value == 3) {
                            return home_selected_entry_3_response;
                        }
                        if (value == 6) {
                            return home_selected_entry_6_response;
                        }
                    }
                }
            }
        }
    }

    if (get_script_flag_mask(sn_mam_pan_give) != 0) {
        return home_mam_pan_give_response;
    }
    return home_default_dialogue_response;
}
