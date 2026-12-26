#include "common.h"
#include "engine/audio.h"
#include "sdk/libspu.h"

/* Dispatches a mode-selected command containing two values scaled by 256. */
void set_spu_cd_or_ext_volume(s32 mode, s16 value_1, s16 value_2)
{
    SpuCommonAttr command;
    s32 scaled_left = (value_1 << 16) >> 8;
    s32 scaled_right = (value_2 << 16) >> 8;

    if ((s16)mode == 0) {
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
