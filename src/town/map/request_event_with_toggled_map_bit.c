#include "slus.h"
#include "shared/runtime_dispatch.h"
#include "common.h"
#include "town/map.h"

/*
 * Requests SCENE_PLACE_RUN with the low bit of runtime_dispatch_state.entry_flags toggled in its
 * final parameter.
 */
void request_event_with_toggled_map_bit(void) {
    request_scene_state_with_parameters(SCENE_PLACE_RUN, 0, 0, 0,
                                        runtime_dispatch_state.entry_flags ^ TOWN_ENTRY_PLACE_MAP);
}
