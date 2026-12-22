#include "engine/audio/spu.h"

typedef struct {
    u16 *ptr;
    u32 pad2[2]; /* pad2 only makes the type larger on purpose; without it the access to spu_registers does not match. */
} D_80079958_t;

extern D_80079958_t spu_registers;

/* Packs one table entry into the low halfword and another entry's low byte into bits 16-23. */
s32 read_spu_register_pair(s32 low_index, s32 high_index)
{
    volatile u16 *table = spu_registers.ptr;
    return ((table[high_index] & 0xFF) << 16) | table[low_index];
}
