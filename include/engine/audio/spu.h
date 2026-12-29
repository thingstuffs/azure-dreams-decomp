#ifndef ENGINE_AUDIO_SPU_H
#define ENGINE_AUDIO_SPU_H

#include "common.h"
#include "sdk/libspu.h"

s32 get_spu_voice_volume(s16 entry_index, s16 *out_left, s16 *out_right);
s32 get_spu_voice_volume_7bit(s16 voice_index, s16 *out_left, s16 *out_right);
s32 set_spu_voice_volume_raw(s16 voice_index, s16 left_volume, s16 right_volume);
s32 set_spu_voice_volume(s32 voice_index, s32 left_volume, s32 right_volume);

#endif
