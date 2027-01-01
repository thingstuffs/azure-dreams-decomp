#ifndef TOWN_MAP_CAMERA_H
#define TOWN_MAP_CAMERA_H

#include "common.h"
#include "shared/entity.h"
#include "shared/vector.h"

typedef struct TownCameraState TownCameraState;
typedef void (*TownCameraCallback)(TownCameraState *);

/* Primary camera state. Offsets are the 32-bit image offsets; pointer members
 * and callback pairs stay pointers when the source is compiled natively. */
struct TownCameraState {
    /* 0x00 */ ObjectPosition *target; /* a position with its motion, as object nodes keep it */
    /* 0x04 */ ObjectPosition *previous_target;
    /* 0x08 */ IntVector3 position; /* the point the view follows (set_view_triplet_source) */
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 steps;
    /* 0x24 */ TownCameraCallback select_target;
    /* 0x28 */ TownCameraCallback track_target;
    /* 0x2C */ ObjectPosition *midpoint_partner;
    /* 0x30 */ ObjectPosition *override_target;
    /* 0x34 */ s32 idle_calls;
};

typedef struct SavedCameraCallbacks {
    TownCameraCallback select_target;
    TownCameraCallback track_target;
} SavedCameraCallbacks;

extern TownCameraState town_camera_chase_state;
extern SavedCameraCallbacks saved_camera_callbacks;
extern ObjectPosition town_position_reference_state; /* the player position the camera follows, with its velocity */
extern ObjectPosition camera_chase_override_target;

extern IntVector3 *town_view_triplet_source;

#endif
