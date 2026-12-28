#include "shared/town_person_ids.h"
#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/event.h"

#include "town/scene/event/home_responses.h"
#include "town/scene.h"
#include "town/data.h"


/* Returns the home response for a speaker; person 0 also sets the ending state and answers by the selected entry,
 * fixing that entry if invalid. */
u8 *set_ending_state_and_select_home_response(struct SceneObjectSet *set, s32 entry_index, s32 person_id) {
    u8 *response;

    if (person_id == 0) {
        set_ending_event_state();
        if (check_event_value_in_list(town_event_state->selected_entry) == 0) {
            town_event_state->selected_entry = find_first_enabled_entry_id();
        }
        if (town_event_state->selected_entry != 0) {
            home_selected_event_in_ending = 1;
            return home_selected_event_response;
        }
        return home_ending_event_response;
    }

    if (person_id == TOWN_PERSON_WREATH) {
        return home_mode_four_response;
    }
    if (person_id == TOWN_PERSON_WEEDY) {
        return scene_mode_response_data;
    }
    if (person_id != TOWN_PERSON_PLAYER) {
        response = select_home_response_first_or_repeat(set, entry_index, person_id);
    } else {
        response = home_default_event_response;
    }
    return response;
}
