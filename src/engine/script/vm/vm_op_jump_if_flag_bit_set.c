#include "common.h"
#include "engine/script.h"

#include "engine/object.h"
#include "engine/script/vm.h"

/* Opcode 0x18: If the 16-bit event flag is set, jump to the 32-bit address. */
u8 *script_jump_if_flag_set(MessageWindow *window) {
    u8 *key_addr = window->cursor;
    u32 key_low_byte = *key_addr;
    u32 key_high_byte = *(key_addr + 1);
    s16 key = (s16)(key_low_byte + (key_high_byte << 8));

    window->cursor = key_addr + 2;
    if (test_resident_bitmap_bit(key) == 0) {
        u8 *next = window->cursor + 4;
        window->cursor = next;
        return next;
    } else {
        u8 *target_bytes = window->cursor;
        u32 target_addr = target_bytes[0] + (target_bytes[1] << 8) +
                          (target_bytes[2] << 16) + ((u32)target_bytes[3] << 24);
        window->cursor = (u8 *)target_addr;
        return window->cursor;
    }
}
