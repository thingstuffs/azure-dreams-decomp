#include "common.h"
#include "town/scene.h"
#include "town.h"
#include "shared/town_building_ids.h"

/* Calls return with is_building_in_slot_first_byte(0xc)! = 0. */
s32 is_bowling_alley_built(void) { return (is_building_in_slot_first_byte(TOWN_BUILDING_BOWLING_ALLEY) != 0); }
