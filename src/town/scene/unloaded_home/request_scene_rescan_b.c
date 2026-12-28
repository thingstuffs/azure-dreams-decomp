#include "common.h"
#include "town/scene/data_access.h"
#include "town.h"
#include "town/data.h"

/* Sets scene_handler_ready. */
void request_scene_rescan_b(void) {
    scene_handler_ready = 1;
}
