#include "engine/scene/command_words.h"

#include "common.h"

/* Inferred present ownership; canonical row body is included unchanged. */
s32 cd_read_command_words = 0;
s32 cd_read_command_second_word = 0;

#include "engine/cd.h"
#include "slus.h"

/* Copies a CD descriptor, packs its size with the low 23 address bits, and waits for the read command. */
void start_cd_read(u32 *source, u8 *buffer)
{
    u8 *saved_buffer;
    s32 low_bits;
    s32 *command;
    const CdReadDescriptor *descriptor = (const CdReadDescriptor *)source;

    saved_buffer = buffer;
    *(CdReadDescriptor *)&cd_read_command_words = *descriptor;
    low_bits = (unsigned long)saved_buffer & 0x7FFFFF;
    command = &cd_read_command_words;
    *command = ((((u32)*command + 0x7FF) >> 11) << 23) | low_bits;
    Control_CD(6, command, saved_buffer);
    drain_cd_command_queue();
}
