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


/* Save the state value in scene_saved_player_value and invoke the state callback with 0. */
void save_player_value_and_run_service_44(void) {
    scene_saved_player_value = town_scene_root->position->script_var_15;
    town_scene_root->services->town_map_del(0);
}

/* Call the context callback with the two global values. */
void build_land_building_from_saved_values(void) {
    town_scene_root->services->BuildLandBuilding(scene_saved_player_value, carpenter_selected_building_id);
}
