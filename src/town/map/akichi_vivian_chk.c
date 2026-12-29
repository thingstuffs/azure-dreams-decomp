#include "shared/town_building_ids.h"
#include "common.h"
#include "shared/game_state.h"
#include "town/map.h"
#include "town/data.h"

/* akichi_vivian_chk: return the ID of the building in the vacant lot seen on the walk with Vivian. */
u8 akichi_vivian_chk(void) {
    return GAME_STATE->building_slots[TOWN_LOT_VIVIAN_WALK][BUILDING_SLOT_CURRENT];
}
