#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

/* Calls the town service came_bright_set with 3. */
void run_scene_service_2d8_with_3(void) {
    town_scene_root->services->came_bright_set(3);
}
