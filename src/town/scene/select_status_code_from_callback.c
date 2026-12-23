#include "common.h"
#include "town/scene.h"

#include "shared/record_ptrs.h"
#include "shared/town_root.h"

/* Stores status code 0x15 or 0x13 according to the callback low result bit. */
s32 select_status_code_from_callback(void) {
    s32 *statusCodePtr;
    s32 statusCode;

    statusCodePtr = &town_scene_root->town_state->town_progress[0].progress.value;
    if (town_scene_root->services->rand_sn(2) & 1) {
        statusCode = 0x15;
    } else {
        statusCode = 0x13;
    }
    *statusCodePtr = statusCode;
    return 1;
}
