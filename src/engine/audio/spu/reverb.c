/* Reverb of the sound chip, and the bank its voices come from. */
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
    sound_ram_reserve_mode[0] = 0;
    SpuSetReverb(SPU_OFF);
    SpuReserveReverbWorkArea(0);
}

/* Sets the SPU reverb mode and records it for the sound RAM reserve. Returns the mode, or -1 on failure. */
s16 set_spu_reverb_mode(s16 value)
{
    SpuReverbAttr attributes;

    attributes.mask = SPU_REV_MODE;
    attributes.mode = value;
    if (SpuSetReverbModeParam(&attributes) != 0) {
        return -1;
    }
    sound_ram_reserve_mode[0] = value;
    return value;
}

/* Set the reverb depth of both channels, each given in steps of 256. */
int set_reverb_depth(short x, short y) {
    SpuReverbAttr attributes;
    int scaled_x = x;
    int scaled_y = y;

    attributes.mask = SPU_REV_DEPTHL | SPU_REV_DEPTHR;
    scaled_x = scaled_x << 8;
    scaled_y = scaled_y << 8;
    attributes.depth.left = scaled_x;
    attributes.depth.right = scaled_y;
    return SpuSetReverbModeParam(&attributes);
}
