#include "common.h"
#include "town/map/building_grid.h"
#include "town/map.h"
#include "town/map/variant_data.h"
#include "shared/game_state.h"

/* Clears record flags, then marks records referenced by nonzero indices in the strided list. */
void mark_referenced_building_records(void) {
    s32 i;

    for (i = 0x42; i >= 0; i--) {
        town_building_records[i].referenced_by_lot = 0;
    }
    for (i = 0; i < TOWN_LOT_COUNT; i++) {
        if (GAME_STATE->building_slots[i][BUILDING_SLOT_CURRENT] != 0) {
            town_building_records[GAME_STATE->building_slots[i][BUILDING_SLOT_CURRENT]].referenced_by_lot = 1;
        }
    }
}
