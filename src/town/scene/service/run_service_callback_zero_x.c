#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

/* Runs town service callback_084 with zero. */
void run_service_callback_zero_x_84_zero(void) {
    town_scene_root->services->callback_084(0);
}
