#include "common.h"
#include "engine/text.h"
#include "frontend/card.h"

/* Find word number limit in two-byte text: give its byte offset, its length and the characters in earlier words,
 * spaces not counted. */
void card_dev_measure_dialog_choice_word(u8 *text, s32 limit, s32 *start_out,
                                         s32 *length_out, s32 *chars_before_out) {
    s32 byte_offset = 0;
    s32 word_length = 0;
    s32 word_index;

    *chars_before_out = 0;
    for (word_index = 0; word_index <= limit; word_index++) {
        *chars_before_out += word_length;
        while (*text == ' ') {
            text++;
            byte_offset++;
        }
        *start_out = byte_offset;
        word_length = 0;
        while (*text != ' ' && *text != 0) {
            text += TEXT_CELL_BYTES;
            word_length++;
        }
        byte_offset += word_length * TEXT_CELL_BYTES;
        *length_out = word_length;
    }
}
