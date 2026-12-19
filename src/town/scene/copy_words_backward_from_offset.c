#include "common.h"
#include "town/scene.h"
#include "dungeon/system/resource.h"

/* Copy words backward from the supplied byte offset in the source and destination. */
void copy_words_backward_from_offset(u8 *dest_addr, u8 *src_addr, s32 byte_count) {
    s32 *dest_word;
    s32 *src_word;
    s32 word;
    s32 byte_offset;
    s32 words_left;

    byte_offset = byte_count;
    dest_word = (s32 *)(dest_addr + byte_offset);
    src_word = (s32 *)(src_addr + byte_offset);
    words_left = (byte_offset / 4);
    if (words_left > 0) {
        do {
            word = *src_word;
            src_word--;
            words_left--;
            *dest_word = word;
            dest_word--;
        } while (words_left > 0);
    }
}
