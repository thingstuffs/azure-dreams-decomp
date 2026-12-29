#include "common.h"
#include "town/scene/resource.h"

/* Calls reserve_twch_load for IDs 6 and 3. */
void reserve_town_characters_6_and_3(void) {
    reserve_twch_load(6);
    reserve_twch_load(3);
}
