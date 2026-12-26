#include "slus/map_state.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"
/* Run town service callback 0x1E8 with code 2. */
void run_service_callback_0x1e8_with_code_2(struct MapRuntimeState *unused_0, struct CdReadCommand *unused_1) {
    town_scene_root->services->reserve_twch_load(2);
}
