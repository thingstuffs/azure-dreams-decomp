#include "common.h"
#include "town.h"

/* Returns whether no entry of the town's pair table begins with 1. */
#include "modules/town_ovl_4d9100.h"
#include "shared/town_building_ids.h"

s32 is_base_player_home_absent(void) { return (is_building_in_slot_first_byte(TOWN_BUILDING_PLAYER_HOME) == 0); }
