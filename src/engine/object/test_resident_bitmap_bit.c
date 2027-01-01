#include "common.h"

#include "engine/object.h"
#include "shared/game_state.h"
#include "script_symbols.h"

/* Test an indexed bit, treating indices zero and one as constant false and true. */
s32 test_resident_bitmap_bit(s16 bit_id) {
    u32 bit_index = bit_id & 0xFFFF;
    u32 bit_value = 1;

    if (bit_index == snf_false) {
        return 0;
    }
    if (bit_index == bit_value) {
        return bit_value;
    }
    return ((GAME_STATE->event_flags[bit_index >> 5]) &
            (bit_value << (bit_id & 0x1F))) != 0;
}
