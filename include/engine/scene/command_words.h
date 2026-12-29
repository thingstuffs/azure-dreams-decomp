#ifndef SLUS_COMMAND_WORDS_H
#define SLUS_COMMAND_WORDS_H

#include "common.h"


/* The CD header of a resource: how many bytes to read, and from where. The object sets hold them, the packed resource
 * lists point at them, and the cache installers pass them to read_cd_data_and_wait, which reads through a copy of its own. */
typedef struct CdReadDescriptor {
    u32 byte_count; /* read_cd_data_and_wait turns it into a CdReadCommand's sectors_and_destination in its own copy */
    u32 location;
} CdReadDescriptor;

/* The record CD command six reads: read_cd_data_and_wait packs the sector count above the low 23 address bits. */
#define CD_READ_ADDRESS_MASK 0x7FFFFF
#define CD_READ_SECTOR_SHIFT 23
typedef struct CdReadCommand {
    u32 sectors_and_destination;
    u32 location;
} CdReadCommand;

/* Builds and submits a command from the source fields and buffer address. */
void read_cd_data_and_wait(CdReadDescriptor *source, u8 *buffer);

/* Masks for the two fields of CdReadCommand.sectors_and_destination. */
enum CdReadFieldMask {
    CD_READ_SECTOR_MASK = 0xFF800000, /* The sector count, which stands above the destination address */
};

#endif
