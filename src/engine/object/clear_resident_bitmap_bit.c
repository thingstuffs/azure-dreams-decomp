#include "common.h"

#include "engine/object.h"
#include "shared/game_state.h"
#include "script_symbols.h"

/* Clears the indexed bit in the fixed flag array, except for indices zero and one. */
void clear_resident_bitmap_bit(s32 flag_id) {
    u32 raw_bit_id = flag_id;
    u32 flag_index = raw_bit_id & 0xFFFF;
    u32 bit_mask = 1;

    if (flag_index == snf_false) {
        return;
    }
    if (flag_index == bit_mask) {
        return;
    }
    GAME_STATE->event_flags[flag_index >> 5] &=
        ~(bit_mask << (raw_bit_id & 0x1F));
}
