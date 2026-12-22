#ifndef SLUS_COMMAND_WORDS_H
#define SLUS_COMMAND_WORDS_H

#include "common.h"


/* Both cache installers supply a byte count followed by the CD location.
 * The command copy replaces the count with a sector count and destination. */
typedef struct CdReadDescriptor {
    u32 byte_count;
    u32 location;
} CdReadDescriptor;

/* The record CD command six reads: start_cd_read packs the sector count above the low 23 address bits. */
typedef struct CdReadCommand {
    u32 sectors_and_destination;
    u32 location;
} CdReadCommand;

extern s32 cd_read_command_second_word;

/* Builds and submits a command from the source fields and buffer address. */

void start_cd_read(u32 *source, u8 *buffer);

#endif
