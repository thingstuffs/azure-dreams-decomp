#include "town/data.h"
#include "town/scene/resource.h"
#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/event.h"


/* Resets the event selection mode, marks the event as dispatched and returns the reset response. */
u8 *reset_selection_mode_and_get_response(void) {
    town_event_state->selection_mode = HOME_EVENT_DEFAULT;
    town_event_state->dispatchState = HOME_DISPATCH_COMPLETE;
    return scene_event_reset_resource;
}
