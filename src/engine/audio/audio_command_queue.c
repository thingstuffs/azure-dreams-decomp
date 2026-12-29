/* The queue of commands for the sound driver: put in, take out, clear. */
#include "common.h"
#include "engine/entity.h"
#include "slus.h"

/* Queue the low 16 bits of command as an audio command; return 0, or -1 if the queue is full. */
short SD_Call(int command)
{
    return enqueue_audio_command(command);
}

/* Append a value to the counted array; return -1 if its 32 slots are full, otherwise 0. */
short enqueue_audio_command(u16 command)
{
    unsigned short count = audio_command_queue[0];
    if (count >= 0x20)
        return -1;
    audio_command_queue[0] = count + 1;
    audio_command_queue[*audio_command_queue] = command;
    return 0;
}

/* Clear the global halfword. */
void clear_audio_command_queue(void) {
    audio_command_queue[0] = 0;
}

/* Pops the oldest queue entry and shifts the rest left, returning zero if empty. */
s32 pop_audio_queue(void)
{
    u16 entry;
    u16 i;

    if (audio_command_queue[0] > 0x20) {
        audio_command_queue[0] = 0x20;
    }
    entry = AUDIO_QUEUE_EMPTY;
    if (audio_command_queue[0] != 0) {
        entry = audio_command_queue[1];
        for (i = 1; i < audio_command_queue[0]; i++) {
            audio_command_queue[i] = audio_command_queue[i + 1];
        }
        audio_command_queue[0] = audio_command_queue[0] - 1;
    }
    return entry;
}
