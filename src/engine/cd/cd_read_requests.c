#include "engine/scene/command_words.h"

#include "engine/cd_commands.h"
#include "common.h"

/* The command last submitted: a copy of the resource's CD header with the sector count and the destination packed
 * into its first word. */
CdReadDescriptor cd_read_command_words = { 0, 0 };

#include "engine/cd.h"
#include "slus.h"

/* Build a disc read request: sector count and 23-bit destination address in one word, then the first sector. */
void pack_tagged_resource_descriptor(int sector_count, void *destination, CdReadCommand *descriptor, int start_sector) {
    descriptor->sectors_and_destination =
        ((u32)destination & CD_READ_ADDRESS_MASK) | (sector_count << CD_READ_SECTOR_SHIFT);
    descriptor->location = start_sector;
}

/* Copies a CD descriptor, packs its size with the low 23 address bits, and waits for the read command. */
void read_cd_data_and_wait(CdReadDescriptor *source, u8 *buffer) {
    CdReadDescriptor *command;

    cd_read_command_words = *source;
    command = &cd_read_command_words;
    /* The first word becomes a CdReadCommand's sectors_and_destination. */
    command->byte_count =
        (((command->byte_count + 0x7FF) >> 11) << CD_READ_SECTOR_SHIFT) | ((u32)buffer & CD_READ_ADDRESS_MASK);
    Control_CD(CdlReadN, command, buffer);
    drain_cd_command_queue();
}
