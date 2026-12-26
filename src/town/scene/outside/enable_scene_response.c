#include "common.h"
#include "town/data.h"

/* Sets scene_response_enabled to one. */
s32 enable_scene_response(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    scene_response_enabled = 1;
    return scene_response_enabled;
}
