/* Buffered SPU voice key changes and paired register-bit updates. */
#include "slus/sound_key_buffer.h"
#include "slus.h"


/* Reads or updates a 24-bit value stored across two words, marking buffered changes. */
u32 update_spu_register_pair(s32 mode, u32 value, s32 low_index, s32 high_index)
{
    u32 result;
    s32 dirty_bit;

    {
        typedef volatile u16 CacheWord;
        u32 high_bits;
        u32 low_word;

        if (spu_register_buffer_flags & 1) {
            CacheWord *branch_words = spu_register_shadow;
            high_bits = (branch_words[high_index] & 0xFF) << 16;
            low_word = branch_words[low_index];
            result = low_word | high_bits;
        } else {
            CacheWord *branch_words = spu_registers;
            high_bits = (branch_words[high_index] & 0xFF) << 16;
            low_word = branch_words[low_index];
            result = low_word | high_bits;
        }
        dirty_bit = 1;
    }

    switch (mode) {
    case 1:
        if (spu_register_buffer_flags & 1) {
            volatile u16 *words = spu_register_shadow;
            words[low_index] |= value;
            words[high_index] |= (value >> 16) & 0xFF;
            spu_register_dirty_flags |= dirty_bit << ((low_index - 0xC6) >> 1);
        } else {
            volatile u16 *words = spu_registers;
            words[low_index] |= value;
            words[high_index] |= (value >> 16) & 0xFF;
        }
        result |= value & 0xFFFFFF;
        break;

    case 0:
        if (spu_register_buffer_flags & 1) {
            volatile u16 *words = spu_register_shadow;
            words[low_index] &= ~value;
            words[high_index] &= ~((value >> 16) & 0xFF);
            spu_register_dirty_flags |= dirty_bit << ((low_index - 0xC6) >> 1);
        } else {
            volatile u16 *words = spu_registers;
            words[low_index] &= ~value;
            words[high_index] &= ~((value >> 16) & 0xFF);
        }
        result &= ~(value & 0xFFFFFF);
        break;

    case 8:
        if (spu_register_buffer_flags & 1) {
            volatile u16 *words = spu_register_shadow;
            words[low_index] = value;
            words[high_index] = (value >> 16) & 0xFF;
            spu_register_dirty_flags |= dirty_bit << ((low_index - 0xC6) >> 1);
        } else {
            volatile u16 *words = spu_registers;
            words[low_index] = value;
            words[high_index] = (value >> 16) & 0xFF;
        }
        result = value & 0xFFFFFF;
        break;
    }
    return result & 0xFFFFFF;
}

