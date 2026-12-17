#include "slus/data.h"
#include "town/scene/event/bar_messages.h"
#include "slus/event_string_fallback_data.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"


extern char D_80020E44[];

extern char *select_address_based_input(long long); /* Unprototyped: retail call passes more arguments than the callee reads */



/* Select event data, using fallback data when an event handler returns null. */
char *select_message_text_from_tables(long long forwarded_arg, s32 event_id)
{
    char *result_addr;

    switch (event_id - 12) {
    case 7:
        result_addr = select_address_based_input(forwarded_arg);
        scene_event_results[0] = result_addr;
        if (result_addr == 0) {
            return bar_address_input_fallback_message;
        }
        return result_addr;
    case 6:
        result_addr = select_response_and_set_sbs32_flags();
        scene_event_results[0] = result_addr;
        if (result_addr != 0) {
            return result_addr;
        }
        return D_80020E44;
    case 40:
    case 41:
    case 42:
        return award_next_unearned_milestone(event_id);
    case 0:
        return event_string_fallback;
    default:
        return scene_string_fallback;
    }
}
