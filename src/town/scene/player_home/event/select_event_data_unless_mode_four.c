#include "shared/town_person_ids.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/event.h"

#include "town/scene/event_buffer_data.h"
#include "town/data.h"
#include "town/scene/event/home_responses.h"

/* Return the speaker's fixed response; advance the event dispatch for everyone but Weedy and Wreath. */
void *select_home_response_and_advance_event_state(struct SceneObjectSet *unused_set, s32 entry_index, s32 person_id) {
    u8 *selected_data;

    if (person_id == TOWN_PERSON_WEEDY) {
        selected_data = scene_mode_event_data;
        return selected_data;
    }
    if (person_id != TOWN_PERSON_WREATH) {
        advance_event_dispatch_state();
        selected_data = home_dispatched_event_response;
    } else {
        selected_data = scene_default_script;
    }
    return selected_data;
}
