#include "common.h"
#include "engine/audio.h"
#include "slus/jtbl_8005EDA0.h"

/* Applies left and right sound volumes scaled by 128 with zero volume modes. */
void sound_set_spu_master_volume(s32 left_volume, s32 right_volume)
{
    SpuCommonAttr sound_params;

    sound_params.mask = 0xF;
    sound_params.mvol.left = left_volume << 7;
    sound_params.mvol.right = right_volume << 7;
    sound_params.mvolmode.left = 0;
    sound_params.mvolmode.right = 0;
    SpuSetCommonAttr(&sound_params);
}
