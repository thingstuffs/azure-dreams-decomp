#ifndef SLUS_SOUND_KEY_BUFFER_H
#define SLUS_SOUND_KEY_BUFFER_H
#include "common.h"
#include "engine/audio/spu.h"

typedef struct {
    u8 pad[0x188];
    volatile u16 keyon_lo;
    volatile u16 keyon_hi;
    u16 keyoff_lo;
    u16 keyoff_hi;
} SpuKeyRegs;

extern u16 *spu_registers;
extern u16 spu_register_shadow[];
extern volatile u16 spu_keyoff_low_shadow;
extern volatile u16 spu_keyoff_high_shadow;

#endif
