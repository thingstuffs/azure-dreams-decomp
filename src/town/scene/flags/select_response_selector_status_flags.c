#include "town/scene/entry_flag_queries.h"
#include "slus/data.h"
#include "slus/event_string_fallback_data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene/flags.h"
#include "town/player/state.h"
#include "town.h"

#include "town/data.h"
extern char D_8001D000[];

/* Selects a response from the selector and status flags, updating flags for special cases. */
char *select_response_selector_status_flags(struct TownObjectSet *entry, s32 entry_index, s32 selection)
{
    s32 selector = selection;
    s32 saved_selector;
    u32 table_index;

    table_index = selector - 12;
    saved_selector = selector;
    switch (table_index) {
    case 7:
        return scene_choice_text;
    case 6:
        return bar_status_flags_selector_18_message;
    case 0:
        if (town_pair_table_has_first(6) != 0) {
            set_script_flag_bit(F_sbs32_pad16);
        }
        if (town_pair_table_has_first(0xB) != 0) {
            set_script_flag_bit(F_sbs32_pad17);
        }
        if (get_script_flag_mask(F_sbs32_pad16) == 0) {
            if (get_script_flag_mask(F_sbs32_pad17) == 0) {
                s32 flag_94a_set;

                if (get_script_flag_mask(F_sbs32_pad30) == 0) {
                    set_script_flag_bit(F_sbs32_pad30);
                    return D_8001D000;
                }
                flag_94a_set = get_script_flag_mask(F_sbs32_pad32);
                if (flag_94a_set == 0) {
                    set_script_flag_bit(F_sbs32_pad32);
                    set_script_flag_bit(F_casino_build);
                    return bar_casino_build_response_text;
                }
                set_script_flag_bit(F_sbs32_pad30);
                return D_8001D000;
            }
        }
        if (get_script_flag_mask(F_sbs32_pad16) != 0) {
            if (get_script_flag_mask(F_sbs32_pad17) == 0) {
                set_script_flag_bit(F_sbs32_pad32);
                set_script_flag_bit(F_casino_build);
                return bar_casino_build_response_text;
            }
        }
        if (get_script_flag_mask(F_sbs32_pad16) == 0) {
            if (get_script_flag_mask(F_sbs32_pad17) != 0) {
                set_script_flag_bit(F_sbs32_pad30);
                return D_8001D000;
            }
        }
        if (get_script_flag_mask(F_sbs32_pad16) != 0) {
            if (get_script_flag_mask(F_sbs32_pad17) != 0) {
                set_script_flag_bit(F_sbs32_pad32);
                set_script_flag_bit(F_casino_build);
                return bar_casino_build_response_text;
            }
        }
        return event_string_fallback;
    case 40:
    case 41:
    case 42:
        return award_next_unearned_milestone(selector);
    default:
        return scene_string_fallback;
    }
}
