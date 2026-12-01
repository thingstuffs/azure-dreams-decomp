#ifndef SLUS_STREAM_CUE_H
#define SLUS_STREAM_CUE_H

#include "common.h"

int *read_sound_stream_cue_pointer(void);
int read_stream_cue_start_offset(void);
void set_cd_cue_and_submit_sound_command(int first, int second, int third, int fourth);

#endif
