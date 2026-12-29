#include "shared/runtime_dispatch.h"
#include "common.h"
#include "slus.h"
#include "town/map/map_cursor_input_g00641.h"
#include "town/map/state.h"

/* Save the building index and request SCENE_PLACE at the cell center with the low bit of the entry flags toggled. */
void select_building_and_toggle_scene_flag(s8 building_id) {
    town_map_selection_state[MAP_SELECTION_BUILDING] = building_id;
    request_scene_state_with_parameters(SCENE_PLACE, ((town_map_selection_state[MAP_SELECTION_X] + 1) << 6) |
                                        MAP_TILE_MIDPOINT,
        ((town_map_selection_state[MAP_SELECTION_Y] + 1) << 6) |
            MAP_TILE_MIDPOINT, -0x100, runtime_dispatch_state.entry_flags ^ TOWN_ENTRY_PLACE_MAP);
}
