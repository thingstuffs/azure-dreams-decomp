#include "engine/camera/interpolation.h"
#include "shared/game_work.h"
#include "common.h"

#include "engine/camera.h"
#include "engine/util.h"




/* Advances a three-component interpolation and deactivates it when complete. */
void advance_camera_interpolation(CameraInterpolationBody *record_data) {
    s32 progress;
    s16 delta_x;
    s16 delta_y;
    s16 delta_z;
    s16 *output;

    output = record_data->output;
    progress = record_data->progress + record_data->step;
    record_data->progress = progress;
    if (progress >= 0x1000) {
        record_data->progress = 0x1000;
        camera_slot_of_body(record_data)->callback = 0;
    }
    delta_x = record_data->delta[0];
    output[0] = (record_data->target[0] - delta_x)
        + ((delta_x * record_data->progress) >> 0xC);
    delta_y = record_data->delta[1];
    output[1] = (record_data->target[1] - delta_y)
        + ((delta_y * record_data->progress) >> 0xC);
    delta_z = record_data->delta[2];
    output[2] = (record_data->target[2] - delta_z)
        + ((delta_z * record_data->progress) >> 0xC);
}
