#include "slus/map_state.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"


/* Call the town service reserve_twch_load with 7. */
void reserve_town_character_7(struct MapRuntimeState *unused_0, struct CdReadCommand *unused_1) {
    town_scene_root->services->reserve_twch_load(7);
}
