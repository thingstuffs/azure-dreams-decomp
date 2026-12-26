#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

void call_scene_service_2f4_fixed(void) {
    town_scene_root->services->town_se_reserve(-1, -5);
}
