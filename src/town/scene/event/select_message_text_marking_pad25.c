#include "slus/data.h"
#include "town/scene/event/bar_messages.h"
#include "slus/event_string_fallback_data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene/event.h"
#include "town/player/state.h"



extern void *select_address_based_input(struct TownObjectSet *, s32); /* Unprototyped: retail call passes more arguments than the callee reads */

/* Select event response data, using a fallback when an event handler returns null. */
void *select_message_text_marking_pad25(struct TownObjectSet *handler_arg_a, s32 handler_arg_b, s32 selector)
{
    void *result;

    switch (selector - 12) {
    case 7:
        /* BYTES: local/global alloc priority: the loop note adds loop-weighted refs (REG_N_REFS) to a value; unwrap swaps callee-saved registers (ledger/onetrip_loadbearing.jsonl: town/func_8070E180). */
        do {
            result = select_address_based_input(handler_arg_a, handler_arg_b);
        } while (0);
        scene_event_results[0] = result;
        if (result != 0) {
            return result;
        }
        return bar_address_input_fallback_message;
    case 6:
        result = select_response_and_set_sbs32_flags();
        scene_event_results[0] = result;
        if (result != 0) {
            return result;
        }
        set_script_flag_bit(F_sbs32_pad25);
        return D_80020934;
    case 40:
    case 41:
    case 42:
        return award_next_unearned_milestone(selector);
    case 0:
        return event_string_fallback;
    default:
        return scene_string_fallback;
    }
}
