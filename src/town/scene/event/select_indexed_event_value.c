#include "town/scene/event/home_responses.h"
#include "town/scene/event_lookup_data.h"
#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/event.h"
#include "town/scene/attach_scene_event_data_and_run_callback.h"
#include "town/data.h"

#include "modules/town_ovl_3fe0d0_p00.h"

/* Returns a fixed address or a state-indexed value, marking the first table lookup. */
s32 select_indexed_event_value(struct TownObjectSet *unused_0, s32 unused_1, s32 selector)
{
    if (selector == 5) {
        return scene_mode_event_data;
    }
    if (selector == 4) {
        return scene_event_data;
    }
    if (selector == 1) {
        return town_indexed_event_values[town_event_state->selected_entry];
    }
    if (town_event_state->response_latch == 0) {
        town_event_state->response_latch = 1;
        return town_first_response_values[town_event_state->selected_entry];
    }
    return town_indexed_event_values[town_event_state->selected_entry];
}
