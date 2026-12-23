#include "town/data.h"
#include "slus/data.h"
#include "slus/event_string_fallback_data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "shared/record_ptrs.h"
#include "town/scene/event.h"
#include "town/player/state.h"
#include "shared/town_root.h"

extern char bar_selector_12_pad11_message[];
extern char bar_selector_12_pad12_message[];

/* Select dialogue from event state and update flags for the selected interaction. */
char *select_message_text_by_pad14(struct TownObjectSet *unused_set, s32 unused_1, s32 dialogue_id)
{

    switch (dialogue_id - 12) {
    case 7:
        if (get_script_flag_mask(F_sbs32_pad14) == 0) {
            return bar_pad14_clear_message;
        }
        return bar_pad14_set_selector_19_message;
    case 6:
        if (get_script_flag_mask(F_sbs32_pad14) == 0) {
            set_script_flag_bit(F_sbs32_pad13);
            set_script_flag_bit(F_sbs32_pad14);
            set_script_flag_bit(F_sbs32_pad35);
            clear_script_flag_bit(F_sbs32_pad34);
            return bar_pad14_clear_selector_18_message;
        }
        return bar_pad14_set_selector_18_message;
    case 0:
        if (get_script_flag_mask(F_sbs32_pad14) == 0) {
            if (get_script_flag_mask(F_sbs32_pad11) != 0) {
                return bar_selector_12_pad11_message;
            }
            if (get_script_flag_mask(F_sbs32_pad12) != 0) {
                return bar_selector_12_pad12_message;
            }
            return event_string_fallback;
        }
        if (get_script_flag_mask(F_sbs32_pad35) != 0) {

            clear_script_flag_bit(F_sbs32_pad35);
            set_script_flag_bit(F_sbs32_pad34);
            town_scene_root->services->callback_258(1);
            if (town_scene_root->position->y < 0x460) {
                return bar_pad35_low_y_message;
            }
            return bar_pad35_high_y_message;
        }
        return bar_pad14_set_selector_12_message;
    case 40:
    case 41:
    case 42:
        return award_next_unearned_milestone(dialogue_id);
    default:
        return scene_string_fallback;
    }
}
