#include "shared/town_person_ids.h"
#include "town/data.h"
#include "slus/data.h"
#include "town/scene/event/bar_messages.h"
#include "slus/event_string_fallback_data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene/event.h"
#include "town/player/state.h"
#include "town/scene.h"


/* Select event response data and set flags when using fallback responses. */
void *select_message_text_marking_pad02(struct SceneObjectSet *handler_arg_a, s32 handler_arg_b, s32 person_id)
{
    void *response;

    switch (person_id) {
    case TOWN_PERSON_BARTEN:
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
    case TOWN_PERSON_OKAMI:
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
    case TOWN_PERSON_HUNTER_52:
    case TOWN_PERSON_HUNTER_53:
    case TOWN_PERSON_HUNTER_54:
        return award_next_unearned_milestone(person_id);
    case TOWN_PERSON_VIVIAN:
        return event_string_fallback;
    default:
        return scene_string_fallback;
    }
}
