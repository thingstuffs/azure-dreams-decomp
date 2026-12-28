#include "common.h"
#include "town/scene.h"
#include "town.h"

/* Calls return with is_building_in_slot_first_byte(0xc)! = 0. */
s32 check_town_table_has_twelve(void) { return (is_building_in_slot_first_byte(0xc) != 0); }
