#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene.h"

#include "town/data.h"

/* Copy the script variable TOWN_VAR_ROW into carpenter_cached_row_index. */
void cache_carpenter_row_from_script(void) {
    carpenter_cached_row_index = town_scene_root->position->variables[TOWN_VAR_ROW];
}
