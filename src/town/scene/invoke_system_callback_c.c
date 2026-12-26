#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "m2c_compat.h"
#include "town/scene.h"
#include "town/data.h"





/* Pass scene_service_map_change_input to the callback at offset 0x21C. */
void invoke_system_callback_21_c(void) {
    town_scene_root->services->door_open_demo_set(&scene_service_map_change_input);
}
