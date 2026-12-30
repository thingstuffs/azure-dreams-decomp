#include "common.h"
#include "engine/audio.h"
#include "sdk/libspu.h"

/* Dispatches a mode-selected command containing two values scaled by 256. */
void set_spu_cd_or_ext_volume(s32 external_input, s16 left_volume, s16 right_volume) {
    SpuCommonAttr command;
    s32 scaled_left = (left_volume << 16) >> 8;
    s32 scaled_right = (right_volume << 16) >> 8;

    if ((s16)external_input == AUDIO_INPUT_CD) {
        command.mask = SPU_COMMON_CDVOLL | SPU_COMMON_CDVOLR;
        command.cd.volume.left = scaled_left;
        command.cd.volume.right = scaled_right;
    } else {
        command.mask = SPU_COMMON_EXTVOLL | SPU_COMMON_EXTVOLR;
        command.ext.volume.left = scaled_left;
        command.ext.volume.right = scaled_right;
    }
    SpuSetCommonAttr(&command);
}
