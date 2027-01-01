#ifndef ENGINE_RESOURCE_CAMERA_SHAKE_H
#define ENGINE_RESOURCE_CAMERA_SHAKE_H
#include "common.h"
#include "shared/entity.h"
#include "shared/vector.h"

/* start_camera_shake sets the high half of the amplitude. While ticks run, each camera update subtracts the
 * step from the full amplitude, not below zero; the last tick clears it. */
typedef struct CameraShakeState {
    s32 amplitude_decrement;
    Fixed1616 amplitude;
    u16 ticks;
} CameraShakeState;

extern CameraShakeState camera_shake_state;
void apply_camera_shake(MATRIX *matrix);
#endif
