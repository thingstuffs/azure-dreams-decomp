#include "slus/data.h"
#include "town/scene/event/bar_messages.h"
#include "slus/event_string_fallback_data.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene.h"




/* Select event data, using fallback data when an event handler returns null. */
char *select_message_text_from_tables(struct TownObjectSet *set, s32 index, s32 event_id)
{
    char *result_addr;

    switch (event_id - 12) {
    case 7:
        /* BYTES: without the loop that runs once, set and event_id are copied to other registers at the entry. */
        do {
            result_addr = select_address_based_input(set, index);
        } while (0);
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
        return bar_pair_fallback_message;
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
