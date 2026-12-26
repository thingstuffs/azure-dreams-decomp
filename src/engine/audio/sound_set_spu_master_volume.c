#include "common.h"
#include "engine/audio.h"
#include "sdk/libspu.h"

/* Applies left and right sound volumes scaled by 128 with zero volume modes. */
void sound_set_spu_master_volume(s32 left_volume, s32 right_volume)
{
    SpuCommonAttr sound_params;

    sound_params.mask = SPU_COMMON_MVOLL | SPU_COMMON_MVOLR | SPU_COMMON_MVOLMODEL | SPU_COMMON_MVOLMODER;
    sound_params.mvol.left = left_volume << 7;
    sound_params.mvol.right = right_volume << 7;
    sound_params.mvolmode.left = SPU_VOICE_DIRECT;
    sound_params.mvolmode.right = SPU_VOICE_DIRECT;
    SpuSetCommonAttr(&sound_params);
}
