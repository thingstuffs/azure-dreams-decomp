#include "common.h"
#include "town/scene.h"
#include "town/scene/event.h"


/* Advance event dispatch when called by the map transition. */
void advance_dispatch_state_on_request(struct MapRuntimeState *unused_transition, s32 unused_request) {
    advance_event_dispatch_state();
}
