#include "town/data.h"
#include "common.h"
#include "town/scene/data_access.h"
#include "town.h"


/* Set the scene_rescan_c_requested flag. */
void request_scene_rescan_c(void) {
    scene_rescan_c_requested = 1;
}
