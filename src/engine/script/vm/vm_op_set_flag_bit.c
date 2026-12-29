#include "common.h"
#include "engine/script.h"

#include "engine/script/vm.h"

#include "engine/object.h"

/* Opcode 0x0C: Set the event flag given by the 16-bit operand. */
void script_set_flag(MessageWindow *window) {
    u8 *operands;
    s32 low;
    s32 high;

    operands = window->cursor;
    low = operands[0];
    high = operands[1];
    window->cursor = operands + 2;
    high <<= 8;
    low += high;
    set_resident_bitmap_bit((s16)low);
}
