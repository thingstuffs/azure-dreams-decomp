#include "shared/town_event_state.h"
#include "town/scene/event/dispatch_resources.h"
#include "common.h"
#include "town/scene/event.h"


/* Increment dispatchState and return the address of scene_dispatch_step_resource. */
u8 *advance_event_state_and_get_resource(void) {
    town_event_state->dispatchState++;
    return scene_dispatch_step_resource;
}
