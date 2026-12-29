#include "common.h"
#include "shared/game_state.h"
#include "town/map.h"
#include "town/menu/window.h"

typedef unsigned long uptr;

/* Set each of the 34 lots to its two starting building IDs and clear the recent building IDs. */
void load_building_slot_states(void)
{
    s32 entry_index;
    TownBuildingSlotRectangle *slot_rectangles;

    slot_rectangles = town_building_slot_rectangles;
    for (entry_index = 0; entry_index < TOWN_LOT_COUNT; entry_index++) {
        GAME_STATE->building_slots[entry_index][BUILDING_SLOT_CURRENT] = slot_rectangles[entry_index].first_building_id;
        GAME_STATE->building_slots[entry_index][BUILDING_SLOT_PENDING] =
            slot_rectangles[entry_index].second_building_id;
    }

    for (entry_index = 0; entry_index < 2; entry_index++) {
        GAME_STATE->recent_building_ids[0][entry_index] = 0;
        GAME_STATE->recent_building_ids[1][entry_index] = 0;
    }
}
