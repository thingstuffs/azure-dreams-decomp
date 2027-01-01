#include "shared/runtime_dispatch.h"
#include "shared/game_state.h"
#include "shared/game_work.h"
#include "town/map/variant_data.h"
#include "town/map/building_cursor_input.h"
#include "town/menu/window.h"
#include "slus.h"

/* Requests SCENE_TOWN just past the selected building's lower edge and clears the selection; with no match uses
 * rectangle 0 and clears town_map_variant instead.
 */
#include "town/map.h"
#include "dungeon/level/movement_limits.h"

void request_town_below_selected_building(void) {
    s32 entry_index = 0x20;
    u8 *selection_state = town_map_selection_state;
    RuntimeDispatchState *dispatch_state = &runtime_dispatch_state;
    TownBuildingSlotRectangle *entries = town_building_slot_rectangles;
    TownBuildingSlotRectangle *entry;
    TownBuildingSlotRectangle *fallback_entries;

    for (; entry_index > 0; entry_index--) {
        entry = entries + entry_index;
        if (GAME_STATE->building_slots[entry_index][BUILDING_SLOT_CURRENT] == selection_state[MAP_SELECTION_BUILDING]) {
            request_scene_state_with_parameters(SCENE_TOWN,
                                                ((entry->x + (entry->width >> 1)) << TILE_SHIFT) | MAP_TILE_MIDPOINT,
                                                ((entry->y + entry->height) << TILE_SHIFT) | MAP_TILE_MIDPOINT, 0,
                                                dispatch_state->entry_flags ^ TOWN_ENTRY_PLACE_MAP);
            selection_state[MAP_SELECTION_BUILDING] = 0;
            return;
        }
    }
    fallback_entries = town_building_slot_rectangles;
    entry = fallback_entries + entry_index;
    request_scene_state_with_parameters(SCENE_TOWN,
                                        ((entry->x + (entry->width >> 1)) << TILE_SHIFT) | MAP_TILE_MIDPOINT,
                                        ((entry->y + entry->height) << TILE_SHIFT) | MAP_TILE_MIDPOINT, 0,
                                        runtime_dispatch_state.entry_flags ^ TOWN_ENTRY_PLACE_MAP);
    town_map_variant = 0;
}
