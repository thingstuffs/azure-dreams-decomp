#include "shared/runtime_dispatch.h"
#include "common.h"
#include "slus.h"
#include "town/map.h"

/* Request SCENE_TOWN_RUN with the low bit of runtime_dispatch_state.entry_flags toggled. */
void request_town_run_with_toggled_flag(void) {
    request_scene_state_with_parameters(SCENE_TOWN_RUN, 0, 0, 0,
                                        runtime_dispatch_state.entry_flags ^ TOWN_ENTRY_PLACE_MAP);
}
