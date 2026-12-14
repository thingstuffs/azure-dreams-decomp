#ifndef ENGINE_AUDIO_SEQUENCE_CONTROL_H
#define ENGINE_AUDIO_SEQUENCE_CONTROL_H

#include "common.h"

void audio_reset_all_voices(void);
void audio_reset_and_release_sequence_banks(void);
void audio_stop_matching_effect_voices(s32 packed_key, s32 packed_channel);
s32 audio_tick_sequence_tracks(void);
void sound_run_guarded_sequence_update(void);

#endif
