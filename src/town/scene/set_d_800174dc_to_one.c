#include "town/data.h"
#include "common.h"

#include "town/scene.h"
/* Stores 1 in camera_preset_rescan_requested. */
void set_d_800174dc_to_one(void) { camera_preset_rescan_requested = 1; }
