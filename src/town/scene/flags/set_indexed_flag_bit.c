#include "common.h"
#include "town/scene/flags.h"
#include "town/devkit.h"

/* Sets a bit in the shared flag bitmap, leaving flag ID 0 unchanged. */
void set_indexed_flag_bit(s32 flag_id) {
    s32 *flag_word;
    s32 word_index;

    if (flag_id != 0) {
        word_index = flag_id / 32;
        flag_word = devkit_state_slots[0]->words + word_index;
        *flag_word |= 1 << (flag_id - (word_index << 5));
    }
}
