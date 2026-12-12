#ifndef ENGINE_RESOURCE_CAMERA_SHAKE_H
#define ENGINE_RESOURCE_CAMERA_SHAKE_H
#include "common.h"
#include "shared/entity.h"
#include "shared/vector.h"

/* initialize_timed_motion_step sets the high half of the amplitude.
 * Each camera update subtracts the step from the full accumulator. */
typedef struct CameraShakeState {
    s32 step;
    Fixed1616 amplitude;
    u16 ticks;
} CameraShakeState;

extern CameraShakeState timed_entity_motion_state;
void apply_camera_shake(MATRIX *matrix);
#endif
