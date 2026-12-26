#include "shared/town_building_ids.h"
#include "common.h"
#include "town/scene/motion.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

/* Builds the land building in slot 2 with palette 0x12. */
void build_scene_land_building(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    town_scene_root->services->BuildLandBuilding(TOWN_LOT_TEMPLE, TOWN_BUILDING_TEMPLE);
}
