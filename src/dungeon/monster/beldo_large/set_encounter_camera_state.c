#include "common.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/monster/beldo_large/encounter_camera.h"

/* Begin a camera state with its timer reset. */
void set_encounter_camera_state(s32 state) {
    EncounterCameraBody *camera = NODE_BODY(beldo_camera_object);

    camera->state = state;
    camera->timer = 0;
}
