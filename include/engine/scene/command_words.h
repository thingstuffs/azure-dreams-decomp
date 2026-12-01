#ifndef SLUS_COMMAND_WORDS_H
#define SLUS_COMMAND_WORDS_H

/* Present C interface; historical filename and TU boundary remain inferred. */
#include "common.h"


typedef struct {
    s32 field_0;
    s32 field_4;
} S_80053CFC;

extern s32 cd_read_command_second_word;

/* Builds and submits a command from the source fields and buffer address. */

void start_cd_read(u32 *source, u8 *buffer);

#endif
