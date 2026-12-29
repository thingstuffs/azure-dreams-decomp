#include "shared/town_building_ids.h"
#include "common.h"
#include "town/scene/motion.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

/* Orders the temple for the temple lot through the town services. */
void build_temple_on_temple_lot(void) {
    town_scene_root->services->BuildLandBuilding(TOWN_LOT_TEMPLE, TOWN_BUILDING_TEMPLE);
}
