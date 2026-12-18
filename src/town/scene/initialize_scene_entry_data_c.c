#include "common.h"
#include "town/scene_entry_sources.h"
#include "town/scene/data_access.h"
#include "town.h"

/* Initialize D_80018BF0 to point to scene_entry_c_initial_data. */
void initialize_scene_entry_data_c(void) {
    D_80018BF0 = scene_entry_c_initial_data;
}
