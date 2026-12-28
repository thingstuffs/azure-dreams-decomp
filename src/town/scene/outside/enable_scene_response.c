#include "common.h"
#include "town/data.h"

/* Sets scene_response_enabled to one. */
s32 enable_scene_response(void) {
    scene_response_enabled = 1;
    return scene_response_enabled;
}
