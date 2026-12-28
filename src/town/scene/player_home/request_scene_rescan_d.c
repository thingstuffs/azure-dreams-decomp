#include "common.h"
#include "town/scene/data_access.h"
#include "town.h"


void request_scene_rescan_d(void) {
    scene_rescan_d_requested = 1;
}
