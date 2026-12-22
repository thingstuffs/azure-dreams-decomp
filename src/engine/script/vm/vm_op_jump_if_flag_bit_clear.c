#include "common.h"
#include "engine/script.h"

#include "engine/object.h"
#include "engine/script/vm.h"

/* Opcode 0x2B: If the 16-bit event flag is clear, jump to the 32-bit address. */
void script_jump_if_flag_clear(MessageWindow *window) {
    u8 *operand_ptr = window->cursor;
    s32 operand = operand_ptr[0] + (operand_ptr[1] << 8);

    window->cursor = operand_ptr + 2;
    if (test_resident_bitmap_bit((s16)operand) == 0) {
        u8 *target_ptr = window->cursor;

        window->cursor = (u8 *)(target_ptr[0] + (target_ptr[1] << 8) +
                                 (target_ptr[2] << 16) + (target_ptr[3] << 24));
    } else {
        window->cursor += 4;
    }
}
