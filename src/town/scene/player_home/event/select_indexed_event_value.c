#include "shared/town_person_ids.h"
#include "town/scene/event/home_responses.h"
#include "town/scene/event_lookup_data.h"
#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/event.h"
#include "town/scene/attach_scene_event_data_and_run_callback.h"
#include "town/data.h"

#include "modules/town_ovl_3fe0d0_p00.h"

/* Weedy and Wreath get fixed replies. The player uses the selected entry's regular reply. Other speakers share one
 * first reply before switching to regular replies. */
u8 *select_indexed_event_value(struct SceneObjectSet *unused_0, s32 unused_1, s32 person_id)
{
    if (person_id == TOWN_PERSON_WEEDY) {
        return scene_mode_event_data;
    }
    if (person_id == TOWN_PERSON_WREATH) {
        return scene_default_script;
    }
    if (person_id == TOWN_PERSON_PLAYER) {
        return town_indexed_event_values[town_event_state->selected_entry];
    }
    if (town_event_state->response_latch == 0) {
        town_event_state->response_latch = 1;
        return town_first_response_values[town_event_state->selected_entry];
    }
    return town_indexed_event_values[town_event_state->selected_entry];
}
