#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "m2c_compat.h"
#include "town/scene.h"



#include "town/data.h"


/* Copy the scene root position's row_index into carpenter_cached_row_index. */
void cache_player_lookup_index(void) {
    carpenter_cached_row_index = town_scene_root->position->row_index;
}
