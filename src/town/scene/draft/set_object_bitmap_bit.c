#include "common.h"
#include "town/scene/flags.h"

#include "shared/record_ptrs.h"
#include "shared/town_root.h"

/* Sets the indexed bit in the current object bitmap unless the index is zero. */
void set_object_bitmap_bit(s32 bit_index) {
    s32 word_index;
    TownResourceContext *context;

    if (bit_index != 0) {
        context = town_scene_root;
        word_index = bit_index / 32;
        context->event_flags[word_index] = (1 << (bit_index - word_index * 32)) | context->event_flags[word_index];
    }
}
