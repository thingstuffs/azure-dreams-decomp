#include "common.h"
#include "engine/audio.h"
#include "slus/jtbl_8005EDA0.h"

/* Dispatches a mode-selected command containing two values scaled by 256. */
void set_spu_cd_or_ext_volume(s32 mode, s32 value_1, s32 value_2)
{
    SpuCommonAttr command;
    s32 scaled_1 = (value_1 << 16) >> 8;
    s32 scaled_2 = (value_2 << 16) >> 8;

    if ((mode << 16) == 0) {
        command.mask = 0xC0;
        command.cd.volume.left = scaled_1;
        command.cd.volume.right = scaled_2;
    } else {
        command.mask = 0xC00;
        command.ext.volume.left = scaled_1;
        command.ext.volume.right = scaled_2;
    }
    SpuSetCommonAttr(&command);
}
