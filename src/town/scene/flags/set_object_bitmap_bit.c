#include "common.h"
#include "town/scene/flags.h"

#include "shared/record_ptrs.h"
#include "shared/town_root.h"

/* Sets the indexed bit in the current object bitmap unless the index is zero. */
void set_object_bitmap_bit(s32 bit_index) {
    s32 *flag_word;
    s32 word_index;
    s32 adjusted_id;
    TownResourceContext *context;

    if (bit_index != 0) {
        context = town_scene_root;
        adjusted_id = bit_index;
        if (bit_index < 0) {
            adjusted_id = bit_index + 0x1F;
        }
        word_index = adjusted_id >> 5;
        flag_word = (s32 *)((word_index * 4) + (long)context->event_flags);
        *flag_word = (1 << (bit_index - (word_index << 5))) | *flag_word;
    }
}
