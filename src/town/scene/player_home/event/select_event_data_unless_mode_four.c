#include "shared/town_person_ids.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/event.h"

#include "town/scene/event_buffer_data.h"
#include "town/data.h"
#include "town/scene/event/home_responses.h"

/* Select data by mode, calling advance_event_dispatch_state for modes other than four and five. */
void *select_event_data_unless_mode_four(struct SceneObjectSet *unused_set, s32 entry_index, s32 person_id) {
    u8 *selected_data;

    if (person_id == TOWN_PERSON_WEEDY) {
        selected_data = scene_mode_event_data;
        return selected_data;
    }
    if (person_id != TOWN_PERSON_WREATH) {
        advance_event_dispatch_state();
        selected_data = home_dispatched_event_response;
    } else {
        selected_data = scene_event_data;
    }
    return selected_data;
}
