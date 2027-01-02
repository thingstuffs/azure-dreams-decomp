/* Clears six selected development bitmap bits named by the page flag tables. */
#include "common.h"
#include "town/devkit.h"
#include "town/data.h"

/* Clears one indexed bit in the shared bitmap. */
static __inline__ void clear_bitmap_bit(s16 id) {
    s32 *word = &devkit_flag_state->flag_words[id / 32];

    *word &= ~(1 << (id % 32));
}

/* Clears the target and source flags of the last three pages. */
void clear_six_devkit_bitmap_bits(void) {
    s32 slot;

    for (slot = 1; slot < 4; slot++) {
        clear_bitmap_bit(devkit_page_target_flags[slot]);
        clear_bitmap_bit(devkit_page_source_flags[slot]);
    }
}
