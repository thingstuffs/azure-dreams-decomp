#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

/* Run town service callback 0x2D8 with code 3. */
void run_scene_service_2d8_with_3(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    town_scene_root->services->came_bright_set(3);
}
