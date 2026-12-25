#include "town/data.h"
#include "common.h"

#include "town/scene.h"
/* Stores 1 in camera_preset_rescan_requested. */
void request_camera_preset_rescan(void) { camera_preset_rescan_requested = 1; }
