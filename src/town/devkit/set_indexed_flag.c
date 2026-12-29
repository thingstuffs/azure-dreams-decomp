#include "common.h"
#include "town/shop/state.h"
#include "town/devkit.h"

/* Set the indexed flag bit unless the index is zero. */
void set_indexed_flag(s32 bit_index) {
    if (bit_index != DEVKIT_ALWAYS_CLEAR) {
        devkit_scene_overlay_work.flag_words[bit_index / 32] |= (1 << (bit_index % 32));
    }
}
