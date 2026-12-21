#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

/* Runs town service callback_2DC with zero. */
void run_service_callback_zero(void) {
    town_scene_root->services->callback_2DC(0);
}
