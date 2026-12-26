#include "slus/map_state.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"


/* Invoke the callback at offset 0x1E8 with code 7. */
void invoke_callback_code_7(struct MapRuntimeState *unused_0, struct CdReadCommand *unused_1) {
    town_scene_root->services->reserve_twch_load(7);
}
