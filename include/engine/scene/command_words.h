#ifndef SLUS_COMMAND_WORDS_H
#define SLUS_COMMAND_WORDS_H

/* Present C interface; historical filename and TU boundary remain inferred. */
#include "common.h"


/* Both cache installers supply a byte count followed by the CD location.
 * The command copy replaces the count with a sector count and destination. */
typedef struct CdReadDescriptor {
    u32 byte_count;
    u32 location;
} CdReadDescriptor;

extern s32 cd_read_command_second_word;

/* Builds and submits a command from the source fields and buffer address. */

void start_cd_read(u32 *source, u8 *buffer);

#endif
