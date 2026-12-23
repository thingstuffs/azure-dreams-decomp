#include "common.h"
#include "town/scene.h"
#include "dungeon/system/resource.h"

/* Copy words backward from the supplied byte offset in the source and destination. */
void copy_words_backward_from_offset(u8 *dest_addr, u8 *src_addr, s32 byte_count) {
    s32 *dest_word = (s32 *)(dest_addr + byte_count);
    s32 *src_word = (s32 *)(src_addr + byte_count);
    s32 words_left;

    for (words_left = byte_count / 4; words_left > 0; words_left--) {
        *dest_word-- = *src_word--;
    }
}
