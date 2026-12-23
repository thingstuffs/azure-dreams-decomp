#include "common.h"
#include "frontend/card.h"

/* Locate a space-delimited word in two-byte text and report its length and preceding character count. */
void find_text_word_bounds(u8 *text, s32 limit, s32 *start_out,
                   s32 *length_out, s32 *total_out)
{
    s32 byte_offset = 0;
    s32 word_length = 0;
    s32 word_index;

    *total_out = 0;
    for (word_index = 0; word_index <= limit; word_index++) {
        *total_out += word_length;
        while (*text == ' ') {
            text++;
            byte_offset++;
        }
        *start_out = byte_offset;
        word_length = 0;
        while (*text != ' ' && *text != 0) {
            text += 2;
            word_length++;
        }
        byte_offset += word_length * 2;
        *length_out = word_length;
    }
}
