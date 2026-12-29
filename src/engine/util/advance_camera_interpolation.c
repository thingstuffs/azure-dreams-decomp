#include "engine/camera/interpolation.h"
#include "shared/game_work.h"
#include "common.h"

#include "engine/camera.h"
#include "engine/util.h"




/* View slot callback: advances the slot's three-component interpolation and deactivates the slot when complete. */
void advance_camera_interpolation(ViewSlotWork *work) {
    ViewSlot *slot = view_slot_of_work(work);
    CameraInterpolationBody *interpolation = &slot->work.interpolation;
    s32 progress;
    s16 delta_x;
    s16 delta_y;
    s16 delta_z;
    s16 *output;

    output = interpolation->output;
    progress = interpolation->progress + interpolation->step;
    interpolation->progress = progress;
    if (progress >= 0x1000) {
        interpolation->progress = 0x1000;
        slot->callback = 0;
    }
    delta_x = interpolation->delta[0];
    output[0] = (interpolation->target[0] - delta_x)
        + ((delta_x * interpolation->progress) >> 0xC);
    delta_y = interpolation->delta[1];
    output[1] = (interpolation->target[1] - delta_y)
        + ((delta_y * interpolation->progress) >> 0xC);
    delta_z = interpolation->delta[2];
    output[2] = (interpolation->target[2] - delta_z)
        + ((delta_z * interpolation->progress) >> 0xC);
}
