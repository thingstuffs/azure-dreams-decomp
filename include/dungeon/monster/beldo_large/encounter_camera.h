#ifndef DUNGEON_MONSTER_BELDO_LARGE_ENCOUNTER_CAMERA_H
#define DUNGEON_MONSTER_BELDO_LARGE_ENCOUNTER_CAMERA_H

#include "common.h"

/* Body of the encounter camera node: create_encounter_camera_controller clears its timer and installs
 * update_encounter_camera_focus on the node, which steps state and phase while the camera moves. */
typedef struct EncounterCameraBody {
    u8 pad_00[0x12];
    s16 state; /* 0x12 */
    u8 pad_14[4];
    s16 timer; /* 0x18 */
    u8 pad_1A[2];
    s16 phase; /* 0x1C */
} EncounterCameraBody;

void update_encounter_camera_focus(EncounterCameraBody *camera);

#endif
