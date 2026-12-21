#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

/* Runs town service callback_2DC with zero. */
void run_scene_service_2dc_zero(void) {
    town_scene_root->services->callback_2DC(0);
}
