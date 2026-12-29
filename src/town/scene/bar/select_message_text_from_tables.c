#include "shared/town_person_ids.h"
#include "slus/data.h"
#include "town/scene/event/bar_messages.h"
#include "slus/event_string_fallback_data.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene.h"
#include "town/scene/object.h"




/* Select event data, using fallback data when an event handler returns null. */
char *select_bar_text_by_person_with_fallbacks(struct SceneObjectSet *set, s32 index, s32 person_id)
{
    char *result_addr;
    SquareSceneEntry *barten_entry = set;

    switch (person_id) {
    case TOWN_PERSON_BARTEN:
        result_addr = get_bar_message_if_sbs32_pad06(barten_entry, index);
        scene_event_results[0] = result_addr;
        if (result_addr == 0) {
            return bar_address_input_fallback_message;
        }
        return result_addr;
    case TOWN_PERSON_OKAMI:
        result_addr = select_response_and_set_sbs32_flags();
        scene_event_results[0] = result_addr;
        if (result_addr != 0) {
            return result_addr;
        }
        return bar_pair_fallback_message;
    case TOWN_PERSON_HUNTER_52:
    case TOWN_PERSON_HUNTER_53:
    case TOWN_PERSON_HUNTER_54:
        return get_bar_milestone_reward(person_id);
    case TOWN_PERSON_VIVIAN:
        return event_string_fallback;
    default:
        return scene_string_fallback;
    }
}
