#include "common.h"
#include "slus.h"
#include "engine/script/opcodes.h"
#include "slus/data.h"

/* Whether a text byte still belongs to the page on show: a new line, text from elsewhere, a call, a jump or a return. */
s32 can_continue_instant_text_at_byte(s8 value) {
    s8 byte_table[9] = {
        SCRIPT_OP_NEW_LINE, MESSAGE_SHOW_VARIABLE, MESSAGE_SHOW_STRING, MESSAGE_SHOW_TEXT_AT, 0,
        SCRIPT_OP_CALL_VARIABLE, SCRIPT_OP_CALL, SCRIPT_OP_RETURN, SCRIPT_OP_JUMP
    };
    s32 byte_index;

    for (byte_index = 0; byte_index < 9; byte_index++) {
        if (value == byte_table[byte_index]) {
            return 1;
        }
    }
    return 0;
}
