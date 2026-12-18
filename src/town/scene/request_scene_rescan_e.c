#include "common.h"
#include "town/scene/data_access.h"
#include "town.h"


/* Set the D_800183F0 flag. */
void request_scene_rescan_e(void) {
    D_800183F0 = 1;
}
