#include "shared/town_building_ids.h"
#include "common.h"
#include "shared/game_state.h"
#include "town/map.h"


/* event_fountain_chk: return the ID of the building in the fountain lot. */
u8 event_fountain_chk(void) {
    return GAME_STATE->building_slots[TOWN_LOT_FOUNTAIN][BUILDING_SLOT_CURRENT];
}
