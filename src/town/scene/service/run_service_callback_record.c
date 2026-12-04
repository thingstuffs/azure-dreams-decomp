#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"


/* Run town service callback 0X218 with this module's record town_overlay_map_change_input (this TOWN module's copy of the town/func_8032D78C wrapper). */
void run_service_callback_0x218_with_record(void) {
    town_scene_root->services->change_map(&town_overlay_map_change_input);
}
