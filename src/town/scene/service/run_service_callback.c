#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

/* Runs town service callback_078 with zero. */
void run_service_callback_0x78(void) {
    town_scene_root->services->callback_078(0);
}
