#include "shared/town_building_ids.h"
#include "common.h"
#include "town/scene/service.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

/* Order the hospital for the hospital lot through the town service. */
void build_hospital_on_hospital_lot(void) {
    town_scene_root->services->BuildLandBuilding(TOWN_LOT_HOSPITAL, TOWN_BUILDING_HOSPITAL);
}
