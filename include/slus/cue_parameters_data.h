#ifndef SLUS_CUE_PARAMETERS_DATA_H
#define SLUS_CUE_PARAMETERS_DATA_H

#include "common.h"

#define CD_CUE_SECTOR_MASK 0xFFFFFF

typedef struct CdCueParameters {
    s32 attenuation_mode;
    s32 base_sector;
    s32 channel_and_start;
    s32 file_and_end;
} CdCueParameters;

extern CdCueParameters cd_cue_parameters;

#endif
