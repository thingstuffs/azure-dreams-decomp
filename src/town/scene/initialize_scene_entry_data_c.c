#include "town/data.h"
#include "common.h"
#include "town/scene_entry_sources.h"
#include "town/scene/data_access.h"
#include "town.h"

/* Initialize weapon_shop_active_sets to point to scene_entry_c_initial_data. */
void initialize_scene_entry_data_c(void) {
    weapon_shop_active_sets = scene_entry_c_initial_data;
}
