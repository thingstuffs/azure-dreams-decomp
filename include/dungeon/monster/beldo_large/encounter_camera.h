#ifndef DUNGEON_MONSTER_BELDO_LARGE_ENCOUNTER_CAMERA_H
#define DUNGEON_MONSTER_BELDO_LARGE_ENCOUNTER_CAMERA_H
#include "shared/sprite_part_command.h"

#include "common.h"
#include "dungeon/monster/beldo_large/encounter_position_data.h"

/* Body of the encounter camera node: create_encounter_camera_controller clears its timer and installs
 * update_encounter_camera_focus on the node, which steps state and octant_offset while the camera moves. */
typedef struct EncounterCameraBody {
    u8 pad_00[0x12];
    s16 state; /* 0x12 */
    u8 pad_14[4];
    s16 timer; /* 0x18 */
    u8 pad_1A[2];
    s16 octant_offset; /* 0x1C */
    u8 pad_1E[0xA];
    SpritePartTexture sprite_source; /* 0x28 */
} EncounterCameraBody;

void update_encounter_camera_focus(EncounterCameraBody *camera);

typedef struct {
    s16 by_octant[8];
} __attribute__((packed)) BeldoCameraYawSteps;

extern BeldoCameraYawSteps beldo_camera_octant_yaw_steps;

#endif
