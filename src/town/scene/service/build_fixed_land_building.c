#include "shared/town_building_ids.h"
#include "common.h"
#include "town/scene/service.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

/* Run town service callback 0x04C with (0x11, 0x10). */
void build_fixed_land_building(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    town_scene_root->services->BuildLandBuilding(TOWN_LOT_HOSPITAL, TOWN_BUILDING_HOSPITAL);
}
