#include "town/data.h"
#include "common.h"
#include "town/scene/data_access.h"
#include "town.h"


/* Set the scene_rescan_e_requested flag. */
void request_scene_rescan_e(void) {
    scene_rescan_e_requested = 1;
}
