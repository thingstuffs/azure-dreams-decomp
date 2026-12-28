/* Service calls with saved player values */
#include "town/scene/service.h"
#include "town/scene/service/selected_building_data.h"

/* Private declarations retained from the member sources. */
/* Service calls with saved player values */

#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/data.h"

typedef void (*Callback)(s32);


/* Keeps the chosen lot, script variable 15, in carpenter_selected_lot and calls the town service town_map_del. */
void save_selected_lot_and_close_town_map(void) {
    carpenter_selected_lot = town_scene_root->position->script_var_15;
    town_scene_root->services->town_map_del(0);
}

/* Orders the chosen building for the saved lot. */
void build_land_building_from_saved_values(void) {
    town_scene_root->services->BuildLandBuilding(carpenter_selected_lot, carpenter_selected_building_id);
}
