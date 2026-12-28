#ifndef ENGINE_AUDIO_SPU_H
#define ENGINE_AUDIO_SPU_H

#include "common.h"
#include "sdk/libspu.h"

s32 get_spu_voice_volume(s16 entry_index, s16 *out_first_value, s16 *out_second_value);
s32 get_spu_voice_volume_7bit(s16 flags_index, s16 *out_first, s16 *out_second);
s32 set_spu_voice_volume_raw(s16 flags_index, s16 first_value, s16 second_value);
s32 set_spu_voice_volume(s32 flag_index, s32 first_value, s32 second_value);

#endif
