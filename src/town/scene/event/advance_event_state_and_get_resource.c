#include "shared/town_event_state.h"
#include "town/scene/event/dispatch_resources.h"
#include "common.h"
#include "town/scene/event.h"


/* Increment the record's byte counter and return scene_dispatch_step_resource. */
void *advance_event_state_and_get_resource(void) {
    town_event_state->dispatchState = (u8) (town_event_state->dispatchState + 1);
    return &scene_dispatch_step_resource;
}
