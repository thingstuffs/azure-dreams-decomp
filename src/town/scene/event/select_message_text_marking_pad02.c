#include "town/data.h"
#include "slus/data.h"
#include "town/scene/event/bar_messages.h"
#include "slus/event_string_fallback_data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene/event.h"
#include "town/player/state.h"



extern void *select_address_based_input(struct TownObjectSet *, s32); /* Unprototyped: retail call passes more arguments than the callee reads */

/* Select event response data and set flags when using fallback responses. */
void *select_message_text_marking_pad02(struct TownObjectSet *handler_arg_a, s32 handler_arg_b, s32 selector)
{
    void *response;

    switch (selector) {
    case 19:
        /* BYTES: without the loop that runs once, two of the values end up in swapped registers and do not match. */
        do {
            response = select_address_based_input(handler_arg_a, handler_arg_b);
        } while (0);
        scene_event_results[0] = response;
        if (response != 0) {
            return response;
        }
        if (get_script_flag_mask(F_sbs32_pad02) == 0) {
            set_script_flag_bit(F_sbs32_pad02);
            return bar_address_input_first_fallback;
        }
        return bar_address_input_fallback_message;
    case 18:
        response = select_response_and_set_sbs32_flags();
        scene_event_results[0] = response;
        if (response != 0) {
            return response;
        }
        if (get_script_flag_mask(F_okami_talk_00) == 0) {
            set_script_flag_bit(F_okami_talk_00);
        }
        set_script_flag_bit(F_sbs32_pad25);
        return bar_okami_talk_fallback_message;
    case 52:
    case 53:
    case 54:
        return award_next_unearned_milestone(selector);
    case 12:
        return event_string_fallback;
    default:
        return scene_string_fallback;
    }
}
