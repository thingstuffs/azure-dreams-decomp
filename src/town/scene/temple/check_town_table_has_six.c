#include "common.h"
#include "town.h"

/* Calls return with is_building_in_slot_first_byte(6)! = 0. */
s32 check_town_table_has_six(void) { return (is_building_in_slot_first_byte(6) != 0); }
