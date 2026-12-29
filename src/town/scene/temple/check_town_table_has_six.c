#include "common.h"
#include "town.h"
#include "shared/town_building_ids.h"

/* Calls return with is_building_in_slot_first_byte(6)! = 0. */
s32 is_casino_built(void) { return (is_building_in_slot_first_byte(TOWN_BUILDING_CASINO) != 0); }
