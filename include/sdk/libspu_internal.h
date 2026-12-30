/* What the routines of libspu share among themselves. The names are those of the library. */
#ifndef SDK_LIBSPU_INTERNAL_H
#define SDK_LIBSPU_INTERNAL_H

#include "common.h"
#include "sdk/libspu.h"

/* Bit 0: register writes are held back in _spu_RQ, and _spu_RQmask marks the register pairs to transfer. */
extern s32 _spu_env;
extern volatile s32 _spu_RQmask;
extern volatile u16 _spu_RQ[];

/* The registers of the sound chip, by halfword: eight for each voice first. */
extern volatile u16 *_spu_RXX;

/* The note of each voice at which its sample sounds unchanged: key in the high byte, fine part in the low. */
extern u16 _spu_voice_centerNote[SPU_VOICE_COUNT];

u32 _SpuSetAnyVoice(s32 voice_operation, u32 voices, s32 low, s32 high);
s32 _spu_FsetRXXa(s32 index, u32 address);
u32 _spu_note2pitch(u16 center_note, u16 center_fine, u16 note, u16 fine);

#endif
