#include "engine/camera/interpolation.h"
#include "shared/game_work.h"
#include "common.h"

#include "engine/camera.h"
#include "engine/util.h"

/* Initializes three-component interpolation state and its update callback. */
void init_three_component_interpolation(CameraInterpolationBody *interpolation, s16 *target, s32 duration,
                                        s16 *current_values) {
    s32 delta_z;

    interpolation->progress = 0;
    interpolation->unk_1C = 0;
    if (duration != 0) {
        interpolation->step = 0x400 / duration;
    } else {
        interpolation->step = 0x1000;
    }
    if (target != NULL) {
        interpolation->target[0] = target[0];
        interpolation->target[1] = target[1];
        interpolation->target[2] = target[2];
        interpolation->delta[0] = target[0] - current_values[0];
        interpolation->delta[1] = target[1] - current_values[1];
        delta_z = (u16)target[2] - (u16)current_values[2];
        interpolation->output = current_values;
        view_slot_of_work(interpolation)->callback = update_camera_interpolation;
        interpolation->delta[2] = delta_z;
    }
}
