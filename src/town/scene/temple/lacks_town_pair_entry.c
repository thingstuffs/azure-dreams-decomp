#include "common.h"
#include "town.h"

/* Calls return with record_value_table_contains_first_byte_d(1)= = 0. */
#include "modules/town_ovl_4d9100.h"

s32 lacks_town_pair_entry(void) { return (is_building_in_slot_first_byte(1) == 0); }
