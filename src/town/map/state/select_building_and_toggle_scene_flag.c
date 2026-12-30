#include "shared/runtime_dispatch.h"
#include "common.h"
#include "slus.h"
#include "town/map/building_cursor_input.h"
#include "town/map/state.h"

/* Save the building index and request SCENE_PLACE at the cell center with the low bit of the entry flags toggled. */
void select_building_and_toggle_scene_flag(s8 building_id) {
    town_map_selection_state[MAP_SELECTION_BUILDING] = building_id;
    request_scene_state_with_parameters(SCENE_PLACE,
                                        ((town_map_selection_state[MAP_SELECTION_X] + 1) << 6) | MAP_TILE_MIDPOINT,
                                        ((town_map_selection_state[MAP_SELECTION_Y] + 1) << 6) | MAP_TILE_MIDPOINT,
                                        -256, runtime_dispatch_state.entry_flags ^ TOWN_ENTRY_PLACE_MAP);
}
