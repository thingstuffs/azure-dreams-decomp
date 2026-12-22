#include "common.h"
#include "engine/script.h"

#include "engine/object.h"
#include "engine/script/vm.h"

/* Opcode 0x0D: Clear the event flag given by the 16-bit operand. */
void script_clear_flag(MessageWindow *window) {
    u8 *cursor = window->cursor;
    s32 low = cursor[0];
    s32 high = cursor[1];

    window->cursor = cursor + 2;
    clear_resident_bitmap_bit((s16)(low + (high << 8)));
}
