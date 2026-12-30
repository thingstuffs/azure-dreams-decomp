#include "common.h"
#include "town/scene.h"
#include "town/scene/event.h"

/* Advance event dispatch when called by the map transition. */
void advance_dispatch_state_on_request(struct MapRuntimeState *unused_transition,
                                       struct CdReadCommand *unused_map_data) {
    advance_event_dispatch_state();
}
