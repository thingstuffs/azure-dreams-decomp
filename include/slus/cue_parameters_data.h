#ifndef SLUS_CUE_PARAMETERS_DATA_H
#define SLUS_CUE_PARAMETERS_DATA_H

#include "common.h"

extern s32 cd_cue_parameters[4];

/* Indices into cd_cue_parameters identify the four words of a sound stream cue. */
enum CdCueWord {
    CD_CUE_ATTENUATION = 0, /* Choose the starting level of the CD sound */
    CD_CUE_BASE_SECTOR = 1, /* Add this disc sector to both relative positions */
    CD_CUE_CHANNEL_AND_START = 2, /* Read the XA channel in the top byte and the starting sector offset below it */
    CD_CUE_FILE_AND_END = 3, /* Read the XA file in the top byte and the ending sector offset below it */
};

#endif
