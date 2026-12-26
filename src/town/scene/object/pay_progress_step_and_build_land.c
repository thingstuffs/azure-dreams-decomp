#include "shared/town_building_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/object.h"
#include "town/scene/progress_data.h"

/* Decrements the object's counter and invokes a callback if the object check succeeds. */
void pay_progress_step_and_build_land(void) {
    GameState *counter_obj;

    counter_obj = town_scene_root->town_state;
    counter_obj->town_money -= scene_progress_step;
    if (check_progress_against_callback() != 0) {
        town_scene_root->services->BuildLandBuilding(TOWN_LOT_FOUNTAIN,
            TOWN_BUILDING_FOUNTAIN);
    }
}
