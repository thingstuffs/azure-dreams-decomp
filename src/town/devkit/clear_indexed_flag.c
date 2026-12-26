#include "common.h"
#include "town/shop/state.h"
#include "town/devkit.h"

/* Clear the indexed flag bit unless the index is one. */
void clear_indexed_flag(s32 bit_index) {
    if (bit_index != 1) {
        devkit_scene_overlay_work.flag_words[bit_index / 32] &= ~(1 << (bit_index % 32));
    }
}
