#ifndef SLUS_SOUND_REGISTER_HELPERS_H
#define SLUS_SOUND_REGISTER_HELPERS_H
#include "sdk/libspu.h"

#include "common.h"

typedef volatile u16 SoundRegister16;

extern u16 *spu_registers;
extern volatile s32 *spu_dma_priority_register;
#include "slus/data.h"
#include "engine/audio/spu/sound_range_records.h"


#endif
