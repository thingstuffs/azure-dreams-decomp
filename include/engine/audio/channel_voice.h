#ifndef INCLUDE_ENGINE_AUDIO_CHANNEL_VOICE_H
#define INCLUDE_ENGINE_AUDIO_CHANNEL_VOICE_H

#include "common.h"

/* The K&R definition takes halfwords, and the arguments are declared as int because that is how they are
 * passed. The function that allocates the slot narrows the return value. */
s32 start_voice_on_channel(s16 channel, s16 bank, s16 program, s16 tone, s16 note, s16 fine_note, s16 left_gain, s16 right_gain);

void sound_set_indexed_voice_volumes(s32 table_index, s32 left_volume, s32 right_volume);

#endif
