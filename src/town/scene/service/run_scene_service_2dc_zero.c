#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

/* Runs town service chg_map_second_house_sel with zero. */
void run_scene_service_2dc_zero(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    town_scene_root->services->chg_map_second_house_sel(0);
}
