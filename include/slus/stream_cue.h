#ifndef SLUS_STREAM_CUE_H
#define SLUS_STREAM_CUE_H

#include "common.h"

struct CdCueParameters;
struct CdCueParameters *read_sound_stream_cue_pointer(void);
int get_stream_cue_seek_sector(void);
void set_cd_cue_and_submit_sound_command(int attenuation_mode, int base_sector, int channel_and_from, int file_and_to);

#endif
