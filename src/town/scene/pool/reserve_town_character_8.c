#include "slus/map_state.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"
/* Call town service reserve_twch_load with 8. */
void reserve_town_character_8(struct MapRuntimeState *unused_0, struct CdReadCommand *unused_1) {
    town_scene_root->services->reserve_twch_load(8);
}
