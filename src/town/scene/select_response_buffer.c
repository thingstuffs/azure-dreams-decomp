#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/event.h"

#include "town/scene/event/home_responses.h"
#include "town/scene.h"
#include "town/data.h"

extern s32 home_selected_event_in_ending;
extern u8 home_selected_event_response[];

/* Selects a response buffer by request type, refreshing state for the initial request. */
u8 *select_response_buffer(struct TownObjectSet *set, s32 entry_index, s32 request) {
    u8 *response;

    if (request == 0) {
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

    if (request == 4) {
        return home_mode_four_response;
    }
    if (request == 5) {
        return scene_mode_response_data;
    }
    if (request != 1) {
        response = resolve_event_response_key(set, entry_index, request);
    } else {
        response = home_default_event_response;
    }
    return response;
}
