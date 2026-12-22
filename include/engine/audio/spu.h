#ifndef ENGINE_AUDIO_SPU_H
#define ENGINE_AUDIO_SPU_H

#include "common.h"
#include "sdk/libspu.h"
#include "shared/spu_voice.h"
#include "engine/audio/spu/sound_reverb.h"

/* Reverb request of SpuSetReverbModeParam: mask names the members to apply, zero applies them all. */
typedef struct SpuReverbAttr {
    /* 0x00 */ u32 mask;
    /* 0x04 */ s32 mode;
    /* 0x08 */ SpuVolume depth;
    /* 0x0C */ s32 delay;
    /* 0x10 */ s32 feedback;
    /* 0x14 */ s32 unk_14;
} SpuReverbAttr;

/* Existing C interfaces with unresolved library attribution. */
s32 SpuSetReverbModeParam(SpuReverbAttr *attributes);
s32 write_spu_transfer_data(void *data, u32 size);
void apply_spu_voice_attributes(SpuVoiceAttr_ *attr);
s32 get_spu_voice_volume(s16 entry_index, s16 *out_first_value, s16 *out_second_value);
s32 get_spu_voice_volume_7bit(s16 flags_index, s16 *out_first, s16 *out_second);
s32 read_spu_register_pair(s32 low_index, s32 high_index);
s32 set_spu_voice_volume_raw(s16 flags_index, s16 first_value, s16 second_value);
s32 set_spu_voice_volume(s32 flag_index, s32 first_value, s32 second_value);

extern SoundReverbParameters spu_reverb_parameter_tables[];

/* Library state the transfer interrupt path shares with the callers: every access is a fresh load or store. */
extern volatile s32 spu_active_voice_mask;
extern volatile s32 spu_buffered_voice_mask;
extern volatile s32 spu_register_dirty_flags;
extern volatile u16 spu_keyon_shadow[10];
extern void (* volatile spu_transfer_callback)(u32);
extern volatile s32 *spu_dma_priority_register;

/* Bit 0: register writes are buffered in the shadow table and flushed later. */
extern s32 spu_register_buffer_flags;

#endif
