#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

/* Run town service callback 0x2D8 with code 3. */
void run_service_callback_0x2d8_with_code_3(void) {
    town_scene_root->services->came_bright_set(3);
}
