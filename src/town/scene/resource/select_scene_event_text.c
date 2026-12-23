#include "slus/data.h"
#include "town/scene/event/bar_messages.h"
#include "slus/event_string_fallback_data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "shared/record_ptrs.h"
#include "town/scene/resource.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town/scene/hooks.h"
#include "town/scene.h"



/* Selects town text and runs the selected handler's fallback actions. */
char *select_scene_event_text(struct TownObjectSet *set, s32 index, s32 text_selector)
{

    switch (text_selector - 12) {
    case 7:
    {
        char *text;
        /* BYTES: without the loop that runs once, set and text_selector are copied to other registers at the entry. */
        do {
            text = select_address_based_input(set, index);
        } while (0);
        scene_event_results[0] = text;
        if (text != 0) {
            return text;
        }
        return bar_address_input_fallback_message;
    }
    case 6:
    {
        char *text = select_response_and_set_sbs32_flags();
        scene_event_results[0] = text;
        if (text != 0) {
            return text;
        }
        set_script_flag_bit(F_sbs32_pad25);
        if (get_script_flag_mask(F_sbs32_pad23) != 0 && is_pair_result_valid_b(13, 6) == 0) {
            town_scene_root->services->set_item_w0(6, 13, 0, 0);
        }
        return bar_pair_fallback_message;
    }
    case 40:
    case 41:
    case 42:
        return award_next_unearned_milestone(text_selector);
    case 0:
        return event_string_fallback;
    default:
        return scene_string_fallback;
    }
}
