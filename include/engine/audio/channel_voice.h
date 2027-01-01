#ifndef INCLUDE_ENGINE_AUDIO_CHANNEL_VOICE_H
#define INCLUDE_ENGINE_AUDIO_CHANNEL_VOICE_H

#include "common.h"

s16 start_effect_tone_on_voice(s16 voice_arg, s16 bank, s16 program, s16 tone, s16 note, s16 fine_note, s16 left_gain,
                               s16 right_gain);

void sound_set_indexed_voice_volumes(s32 voice_index, s32 left_volume, s32 right_volume);

#endif
