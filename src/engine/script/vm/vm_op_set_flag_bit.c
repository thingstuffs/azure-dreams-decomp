#include "common.h"
#include "engine/script.h"

#include "engine/script/vm.h"

#include "engine/object.h"

/* Opcode 0x0C: Set the event flag given by the 16-bit operand. */
void script_set_flag(MessageWindow *window) {
    u8 *data;
    s32 low;
    s32 high;

    data = window->cursor;
    low = data[0];
    high = data[1];
    window->cursor = data + 2;
    high <<= 8;
    low += high;
    set_resident_bitmap_bit((s16)low);
}
