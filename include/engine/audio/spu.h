#ifndef ENGINE_AUDIO_SPU_H
#define ENGINE_AUDIO_SPU_H

#include "common.h"
#include "sdk/libspu.h"
#include "shared/spu_voice.h"
#include "engine/audio/spu/sound_reverb.h"

/* Existing C interfaces with unresolved library attribution. */
s32 SpuSetReverbModeParam(void *request);
s32 write_spu_transfer_data(s32 data, u32 size);
void apply_spu_voice_attributes(SpuVoiceAttr_ *attr);
s32 get_spu_voice_volume(s16 entry_index, s16 *out_first_value, s16 *out_second_value);
s32 get_spu_voice_volume_7bit(s16 flags_index, s16 *out_first, s16 *out_second);
s32 read_spu_register_pair(s32 low_index, s32 high_index);
s32 set_spu_voice_volume_raw(s16 flags_index, s16 first_value, s16 second_value);
s32 set_spu_voice_volume(s32 flag_index, s32 first_value, s32 second_value);

extern SoundReverbParameters spu_reverb_parameter_tables[];

#endif
