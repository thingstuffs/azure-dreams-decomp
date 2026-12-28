#include "common.h"
#include "slus.h"
#include "town/scene/resource.h"

/* Run two setup routines, then call reserve_twch_load with mode 2. */
void load_nametwin_and_queue_character_two(void) {
    invalidate_monster_status_cache();
    load_bin_nametwin();
    reserve_twch_load(2);
}
