#include "shared/town_building_ids.h"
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
#include "town/shop/home_rank.h"

/* Pick the home dialogue from progress flags, deepest floor and town state; each first invitation sets its once-only
 * flag. */
u8 *select_next_dialogue_line(void) {
    s32 repeat_visit;
    s32 service_result;
    s32 selected_entry;

    repeat_visit = 0;
    if (get_script_flag_mask(Ft_home01_rees_once) == 0) {
        set_script_flag_bit(Ft_home01_rees_once);
    } else {
        repeat_visit = 1;
    }

    if (get_script_flag_mask(repeat_visit) == 0 && get_deepest_floor() != 0) {
        TownResourceContext *root;
        TownEventState *event_state;

        if (get_deepest_floor() >= 5) {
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
            if (root->services->get_player_homerank(0) == HOME_RANK_BASE) {
                return home_storage_room_response;
            }
        }

        service_result = town_scene_root->services->get_player_homerank(0);
        if (service_result > HOME_RANK_BASE) {
            GameState *town = town_scene_root->town_state;
            if (town->building_slots[TOWN_LOT_TEMPLE][BUILDING_SLOT_CURRENT] != TOWN_BUILDING_TEMPLE &&
                town->building_slots[TOWN_LOT_TEMPLE][BUILDING_SLOT_PENDING] != TOWN_BUILDING_TEMPLE) {
                if (get_script_flag_mask(F_ie_otera_no_sasoi_once) == 0) {
                    set_script_flag_bit(F_ie_otera_no_sasoi_once);
                    return home_temple_first_response;
                }
            }
        }

        event_state = town_event_state;
        if (event_state->event_phase == 2) {
            if (event_state->selection_mode == HOME_EVENT_SELECTED) {
                if (event_state->dispatchState == HOME_DISPATCH_PENDING) {
                    if (town_scene_root->services->get_player_homerank(0) == HOME_RANK_FULLY_EXPANDED) {
                        if (count_listed_enabled_records() >= 3) {
                            return home_multi_entry_response;
                        }
                        if (count_listed_enabled_records() == 1) {
                            TownEventState *same_event_state;

                            same_event_state = town_event_state;
                            selected_entry = same_event_state->selected_entry;
                            if (selected_entry == 1) {
                                return home_selected_entry_1_response;
                            }
                            if (selected_entry == 2) {
                                return home_selected_entry_2_response;
                            }
                            if (selected_entry == 3) {
                                return home_selected_entry_3_response;
                            }
                            if (selected_entry == 6) {
                                return home_selected_entry_6_response;
                            }
                        }
                    } else {
                        TownEventState *same_event_state;

                        same_event_state = town_event_state;
                        selected_entry = same_event_state->selected_entry;
                        if (selected_entry == 1) {
                            return home_selected_entry_1_response;
                        }
                        if (selected_entry == 2) {
                            return home_selected_entry_2_response;
                        }
                        if (selected_entry == 3) {
                            return home_selected_entry_3_response;
                        }
                        if (selected_entry == 6) {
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
