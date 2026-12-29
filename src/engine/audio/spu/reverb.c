/* SPU reverb settings and work area reservation. */
#include "common.h"
#include "slus.h"
#include "slus/jtbl_80057A94.h"

void enable_spu_reverb(void) {
    SpuReserveReverbWorkArea(1);
    SpuSetReverb(SPU_ON);
}

/* Clears sound_ram_reserve_mode and disables both SPU reverb and its reserved work area. */
void audio_disable_reverb(void)
{
    sound_ram_reserve_mode[0] = SPU_REV_MODE_OFF;
    SpuSetReverb(SPU_OFF);
    SpuReserveReverbWorkArea(0);
}

/* Sets the SPU reverb mode and records it for the sound RAM reserve. Returns the mode, or -1 on failure. */
s16 set_spu_reverb_mode(s16 reverb_mode)
{
    SpuReverbAttr attributes;

    attributes.mask = SPU_REV_MODE;
    attributes.mode = reverb_mode;
    if (SpuSetReverbModeParam(&attributes) != 0) {
        return -1;
    }
    sound_ram_reserve_mode[0] = reverb_mode;
    return reverb_mode;
}

/* Set the reverb depth of both channels, each given in steps of 256. */
int set_reverb_depth(short left_depth, short right_depth) {
    SpuReverbAttr attributes;
    int scaled_left = left_depth;
    int scaled_right = right_depth;

    attributes.mask = SPU_REV_DEPTHL | SPU_REV_DEPTHR;
    scaled_left = scaled_left << 8;
    scaled_right = scaled_right << 8;
    attributes.depth.left = scaled_left;
    attributes.depth.right = scaled_right;
    return SpuSetReverbModeParam(&attributes);
}
