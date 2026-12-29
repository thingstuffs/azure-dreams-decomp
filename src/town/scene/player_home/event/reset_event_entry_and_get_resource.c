#include "town/data.h"
#include "town/scene/resource.h"
#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/event.h"


/* Resets the event selection mode, marks the event as dispatched and returns the reset response. */
void *reset_selection_mode_and_get_response(void) {
    town_event_state->selection_mode = 0;
    town_event_state->dispatchState = 2;
    return scene_event_reset_resource;
}
