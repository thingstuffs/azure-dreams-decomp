#ifndef ENGINE_CAMERA_INTERPOLATION_H
#define ENGINE_CAMERA_INTERPOLATION_H
#include "common.h"
#include "shared/vec3s.h"
/* Callback data begins four bytes after the containing ViewSlot's callback.
 * Each delta is the new target less the value at the start; progress has 12 fraction bits. */
typedef struct CameraInterpolationBody {
    s16 *output; /* the three coordinates that are moved */
    s16 delta[3];
    u8 pad_0A[2];
    s16 target[3];
    u8 pad_12[2];
    s32 progress;
    s32 step;
    s32 unk_1C;
} CameraInterpolationBody;
#endif
