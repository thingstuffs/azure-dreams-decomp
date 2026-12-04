#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

/* Slot 0x2DC of the town service table (still padding in shared/town_services.h). */

/* Runs town service callback_2DC with zero. */
void run_scene_service_2dc_zero(void) {
    ((TownServiceSlot2DC *)town_scene_root->services)->callback_2DC(0);
}
