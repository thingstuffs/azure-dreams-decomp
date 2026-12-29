#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

/* Call town service reserve_twch_load with 1. */
void reserve_town_character_1(void) {
    town_scene_root->services->reserve_twch_load(1);
}
