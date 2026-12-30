#include "shared/town_person_ids.h"
#include "slus/data.h"
#include "town/scene/event/bar_messages.h"
#include "slus/event_string_fallback_data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene/event.h"
#include "town/player/state.h"
#include "town/scene.h"
#include "town/scene/object.h"

/* Select event response data, using a fallback when an event handler returns null. */
u8 *select_message_text_marking_pad25(struct SceneObjectSet *set, s32 entry_index, s32 person_id) {
    void *result;
    SquareSceneEntry *barten_entry = set;

    switch (person_id) {
    case TOWN_PERSON_BARTEN:
        result = get_bar_message_if_sbs32_pad06(barten_entry, entry_index);
        scene_event_results[0] = result;
        if (result != NULL) {
            return result;
        }
        return bar_address_input_fallback_message;
    case TOWN_PERSON_OKAMI:
        result = select_response_and_set_sbs32_flags();
        scene_event_results[0] = result;
        if (result != NULL) {
            return result;
        }
        set_script_flag_bit(F_sbs32_pad25);
        return bar_pad25_message;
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
