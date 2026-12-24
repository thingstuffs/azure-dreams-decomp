#include "engine/scene/command_words.h"

#include "engine/cd_commands.h"
#include "common.h"

/* The command last submitted: a copy of the resource's CD header with the sector count and the destination packed
 * into its first word. */
CdReadDescriptor cd_read_command_words = { 0, 0 };

#include "engine/cd.h"
#include "slus.h"

/* Copies a CD descriptor, packs its size with the low 23 address bits, and waits for the read command. */
void start_cd_read(CdReadDescriptor *source, u8 *buffer)
{
    s32 low_bits;
    CdReadDescriptor *command;

    cd_read_command_words = *source;
    low_bits = (unsigned long)buffer & 0x7FFFFF;
    command = &cd_read_command_words;
    /* The first word becomes sector count << 23 | low address bits. */
    command->byte_count = (((command->byte_count + 0x7FF) >> 11) << 23) | low_bits;
    Control_CD(CdlReadN, command, buffer);
    drain_cd_command_queue();
}
