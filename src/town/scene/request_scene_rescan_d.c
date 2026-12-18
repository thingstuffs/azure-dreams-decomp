#include "common.h"
#include "town/scene/data_access.h"
#include "town.h"


/* Sets D_8001E964 to 1. */
void request_scene_rescan_d(void) {
    D_8001E964 = 1;
}
