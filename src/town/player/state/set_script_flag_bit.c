#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/script_flags.h"
#include "town/player/state.h"

/* Sets the indexed bit in the global bitfield, ignoring index zero. */
void set_script_flag_bit(s32 bit_index)
{
    s32 value;
    s32 *dst_word;
    s32 *src_word;
    s32 word_index;
    s32 table;
    s32 biased_index;
    u32 bit_mask;

    if (bit_index != 0) {
        value = ((s32)town_scene_root);

        biased_index = bit_index;
        word_index = (biased_index / 32);
        table = *(s32 *)(value + 0x18);
        dst_word = (s32 *)(word_index * 4 + table);

        src_word = town_scene_root->object_bitmap + word_index;

        value = bit_index;
        bit_mask = 1 << (bit_index % 32);
        *dst_word = bit_mask | *src_word;
    }
}
