#include "common.h"
#include "slus.h"
#include "town/scene/resource.h"

/* Invalidate the monster status cache, queue the read of NAMETWIN and ask for town character 2. */
void load_nametwin_and_queue_character_two(void) {
    invalidate_monster_status_cache();
    load_bin_nametwin();
    reserve_twch_load(2);
}
