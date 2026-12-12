#include "common.h"
#include "engine/camera.h"

/* Source struct: only the high halfwords (offsets 2, 6, 0xA) of what appear to be
   three consecutive 32-bit fields are read -- likely a Vec3 of fixed-point/s32
   values, of which only the upper 16 bits (integer part) are used here. */
typedef struct S_8004D45C_Src {
    s16 unk0;
    s16 f2;
    s16 unk4;
    s16 f6;
    s16 unk8;
    s16 fA;
} S_8004D45C_Src;

/* Packs the source's high halfwords, preserving NULL, and calls set_camera_targets with a 16-bit value. */
void set_camera_targets_packed(S_8004D45C_Src *source, struct CameraRotationTarget *forwarded_ptr, u32 value, s32 forwarded_value) {
    s16 high_words[3];
    s16 *packed_source = 0;

    if (source != 0) {
        high_words[0] = source->f2;
        high_words[1] = source->f6;
        high_words[2] = source->fA;
        packed_source = high_words;
    }
    set_camera_targets(packed_source, forwarded_ptr, value & 0xFFFF);
}
