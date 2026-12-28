#include "town/data.h"
#include "town/scene/resource.h"
#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/event.h"


/* Reset byte 5 and set byte 1 of the first entry, then return scene_event_reset_resource. */
void *reset_selection_mode_and_get_response(void) {
    town_event_state->selection_mode = 0;
    town_event_state->dispatchState = 2;
    return scene_event_reset_resource;
}
