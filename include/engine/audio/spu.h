#ifndef ENGINE_AUDIO_SPU_H
#define ENGINE_AUDIO_SPU_H

#include "common.h"
#include "sdk/libspu.h"
#include "shared/spu_voice.h"

void apply_spu_voice_attributes(SpuVoiceAttr_ *attr);
s32 get_spu_voice_volume(s16 entry_index, s16 *out_first_value, s16 *out_second_value);
s32 get_spu_voice_volume_7bit(s16 flags_index, s16 *out_first, s16 *out_second);
s32 set_spu_voice_volume_raw(s16 flags_index, s16 first_value, s16 second_value);
s32 set_spu_voice_volume(s32 flag_index, s32 first_value, s32 second_value);

/* Library state: every access is a fresh load or store. */
extern volatile u16 *spu_registers;
extern volatile s32 spu_register_dirty_flags;

/* Bit 0: register writes are buffered in the shadow table and flushed later. */
extern s32 spu_register_buffer_flags;

#endif
