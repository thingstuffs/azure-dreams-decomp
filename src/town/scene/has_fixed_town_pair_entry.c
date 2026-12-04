#include "common.h"
#include "town.h"


/* Calls town_pair_table_has_first with selector 0x10. */
void has_fixed_town_pair_entry(void) {
    town_pair_table_has_first(0x10);
}
