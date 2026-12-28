#include "shared/runtime_dispatch.h"
#include "common.h"
#include "slus.h"
#include "town/map/map_cursor_input_g00641.h"
#include "town/map/state.h"

/* Store the state and issue an update at the grid cell center using the alternate buffer. */
void select_building_and_toggle_scene_flag(s8 state) {
    town_map_selection_state[6] = state;
    request_scene_state_with_parameters(SCENE_PLACE, ((town_map_selection_state[0] + 1) << 6) | 0x20,
        ((town_map_selection_state[1] + 1) << 6) | 0x20, -0x100, runtime_dispatch_state.entry_flags ^ 1);
}
