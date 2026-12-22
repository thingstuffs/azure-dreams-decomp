#include "engine/audio/spu.h"
#include "engine/audio/spu/sound_register_helpers.h"

/* Packs one table entry into the low halfword and another entry's low byte into bits 16-23. */
s32 read_spu_register_pair(s32 low_index, s32 high_index)
{
    volatile u16 *table = spu_registers;
    return ((table[high_index] & 0xFF) << 16) | table[low_index];
}
