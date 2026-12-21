#include "common.h"
#include "shared/position_views.h"
#include "engine/camera.h"

/* Packs the source's high halfwords, preserving NULL, and calls set_camera_targets with a 16-bit value. */
void set_camera_targets_packed(SignedPositionView *source, struct CameraRotationTarget *forwarded_ptr, u32 value, s32 forwarded_value) {
    s16 high_words[3];
    s16 *packed_source = 0;

    if (source != 0) {
        high_words[0] = source->x;
        high_words[1] = source->y;
        high_words[2] = source->z;
        packed_source = high_words;
    }
    set_camera_targets(packed_source, forwarded_ptr, value & 0xFFFF);
}
