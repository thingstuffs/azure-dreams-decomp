/* Service calls with saved player values
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - PD:town/ll34_5db800_80016000:800183C8, PD:town/ll34_5db800_80016000:800183D0.
 * PD:town/ll34_5db800_80016000:800183C8
 * PD:town/ll34_5db800_80016000:800183D0
 */
#include "town/scene/service.h"
#include "town/scene/service/selected_building_data.h"

/* Private declarations retained from the member sources. */
/* Service calls with saved player values */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - PD:town/ll34_5db800_80016000:800183C8, PD:town/ll34_5db800_80016000:800183D0. */

#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/data.h"

typedef void (*Callback)(s32);


/* Save the state value in scene_saved_player_value and invoke the state callback with 0. */
void save_player_value_and_run_service_44(void) {
    scene_saved_player_value = town_scene_root->position->unk_3C;
    town_scene_root->services->callback_044(0);
}

/* Call the context callback with the two global values. */
void build_land_building_from_saved_values(void) {
    town_scene_root->services->BuildLandBuilding(scene_saved_player_value, carpenter_selected_building_id);
}
